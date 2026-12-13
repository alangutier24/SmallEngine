#ifndef DEBUG_WINDOW_H
#define DEBUG_WINDOW_H

class Window;

class DebugWindow
{
    public:
        DebugWindow(Window& window_);
        ~DebugWindow();

        DebugWindow(const DebugWindow&) = delete;
        DebugWindow& operator=(const DebugWindow&) = delete;

        void BeginFrame();
        void EndFrame();

};

#endif