// UI automation (`Write --automation <path>`, tests): linked into WriteTest always, and into Write only for
//  dev builds (desktop, AUTOMATION=1 - default except for release packages; see Makefile).  Application
//  calls this code only through Application::devHooks, set by the static initializer below, so Write links
//  w/o it.  Also debug keyboard shortcuts (see AppDevHooks::onKey()).

#include "application.h"
#include "ugui/svggui_platform.h"
#include "ugui/uidriver.h"
#include "ugui/svggui.h"
#include <thread>
#include <chrono>
#include <memory>
#include <cstdio>
#include <mutex>

// detached automation threads (FIFO/TCP readers, wake timer) wake the event loop (incl. via queueCommand()) only
//  while holding threadsMutex and if !threadsStopped, so they can't use the display after DevHooks::shutdown()
//  (platform shutdown closes it; on Linux, XSendEvent after XCloseDisplay crashed)
static std::mutex threadsMutex;
static bool threadsStopped = false;

// drive app w/ text commands (see UiDriver::queueCommand) read from path (e.g. a FIFO, reopened after each
//  writer closes it) or stdin if path is "-"; replies are written to path + ".out" (stdout for stdin)
static bool startAutomation(const std::string& path)
{
  static std::unique_ptr<UiDriver> driver;
  static FILE* replyOut = NULL;
  if(driver) return false;  // already started
  if(path == "-")
    replyOut = stdout;
  else {
    replyOut = fopen((path + ".out").c_str(), "w");
    if(!replyOut) {
      PLATFORM_LOG("Unable to open %s.out\n", path.c_str());
      return false;
    }
  }
  driver.reset(new UiDriver(Application::gui));
  driver->modalTimeout = 0;  // dialogs stay open until commands close them
  driver->replyFn = [](const std::string& r){ fputs(r.c_str(), replyOut); fflush(replyOut); };
  driver->onQuit = [](){ Application::finish(); };
  Application::uiDriver = driver.get();
  UiDriver* d = driver.get();
  // reader thread blocks in open/read, so it is detached (process exit ends it)
  std::thread([d, path](){
    for(;;) {
      FILE* in = path == "-" ? stdin : fopen(path.c_str(), "r");  // blocks until a writer opens FIFO
      if(!in) return;
      char buf[4096];
      while(fgets(buf, sizeof(buf), in)) {
        std::lock_guard<std::mutex> lock(threadsMutex);
        if(threadsStopped) { return; }
        d->queueCommand(buf);  // wakes event loop
      }
      if(in == stdin) return;
      fclose(in);
    }
  }).detach();
  // event loop may not wake w/o input events (on real platforms), so wake periodically for wait/sleep commands
  std::thread([](){
    for(;;) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
      std::lock_guard<std::mutex> lock(threadsMutex);
      if(threadsStopped) { return; }
      PLATFORM_WakeEventLoop();
    }
  }).detach();
  PLATFORM_LOG("UI automation: reading commands from %s\n", path == "-" ? "stdin" : path.c_str());
  return true;
}

static class AppDevHooks : public DevHooks {
public:
  bool startAutomation(const std::string& path) override { return ::startAutomation(path); }
  void poll() override {
    // requests are made from event handlers, so layout for this main loop iteration has run
    if(!pendingLayoutSvg.empty()) {
      Window* win = Application::gui->windowfromSDLID(layoutSvgWinId);
      win = win ? win : Application::gui->windows.front();
      UiDriver::saveLayoutSvg(win->modalOrSelf(), pendingLayoutSvg.c_str());
      SvgGui::debugLayout = false;
      pendingLayoutSvg.clear();
    }
    if(Application::uiDriver) { Application::uiDriver->poll(); }
  }
  // PrintScreen: layout SVG after a full layout w/ SvgGui::debugLayout set (see UiDriver::saveLayoutSvg()),
  //  Shift+PrintScreen: layout SVG w/o rerunning layout, Ctrl+PrintScreen: toggle SvgGui::debugDirty
  bool onKey(SDL_Event* event) override {
    if(event->key.keysym.sym != SDLK_PRINTSCREEN) { return false; }
    if(event->key.keysym.mod & KMOD_CTRL)
      SvgGui::debugDirty = !SvgGui::debugDirty;
    else {
#if PLATFORM_WIN
      pendingLayoutSvg = "C:/Temp/debug_layout.svg";
#else
      pendingLayoutSvg = "/home/mwhite/styluslabs/usvg/test/debug_layout.svg";
#endif
      layoutSvgWinId = event->key.windowID;
      // full layout w/ layout:ltwh attributes (Shift+PrintScreen to skip)
      if(!(event->key.keysym.mod & KMOD_SHIFT))
        SvgGui::debugLayout = true;
    }
    return true;
  }
  void shutdown() override {
    std::lock_guard<std::mutex> lock(threadsMutex);
    threadsStopped = true;
  }
private:
  std::string pendingLayoutSvg;
  uint32_t layoutSvgWinId = 0;
} appDevHooks;

// Application::devHooks is constant initialized (NULL), so setting it from a static initializer is safe
static struct AutomationInit {
  AutomationInit() { Application::devHooks = &appDevHooks; }
} automationInit;
