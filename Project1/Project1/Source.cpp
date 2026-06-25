#include "GraphicEditor.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {
    GraphicEditor::GraphicEditor editor;
    editor.CreateMainWindow(hInstance, nCmdShow);
    editor.Run();
    return 0;
}