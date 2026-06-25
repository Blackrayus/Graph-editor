#pragma once
#ifndef GRAPHIC_EDITOR_H
#define GRAPHIC_EDITOR_H

#include <vector>
#include <string>
#include <cmath>
#include <windows.h>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

namespace GraphicEditor {

    // Базовый класс для всех графических объектов
    class GraphicObject {
    protected:
        int X, Y;
        COLORREF Color;
        bool IsSelected;

    public:
        GraphicObject(int x = 0, int y = 0, COLORREF color = RGB(0, 0, 0))
            : X(x), Y(y), Color(color), IsSelected(false) {}

        virtual ~GraphicObject() {}

        virtual void Draw(HDC hdc) = 0;
        virtual bool Contains(int x, int y) = 0;
        virtual void Move(int dx, int dy) {
            X += dx;
            Y += dy;
        }

        void SetSelected(bool selected) { IsSelected = selected; }
        bool GetSelected() const { return IsSelected; }
        void SetColor(COLORREF color) { Color = color; }
        virtual std::string GetType() const = 0;
    };

    // Класс для линии
    class Line : public GraphicObject {
    private:
        int EndX, EndY;

    public:
        Line(int x1, int y1, int x2, int y2, COLORREF color = RGB(0, 0, 0))
            : GraphicObject(x1, y1, color), EndX(x2), EndY(y2) {}

        void Draw(HDC hdc) override {
            HPEN pen = CreatePen(PS_SOLID, 2, Color);
            HPEN oldPen = (HPEN)SelectObject(hdc, pen);

            MoveToEx(hdc, X, Y, NULL);
            LineTo(hdc, EndX, EndY);

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);
                Rectangle(hdc, X - 5, Y - 5, X + 5, Y + 5);
                Rectangle(hdc, EndX - 5, EndY - 5, EndX + 5, EndY + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            DeleteObject(pen);
        }

        bool Contains(int x, int y) override {
            // Простая проверка близости к линии
            int dist = abs((EndY - Y) * x - (EndX - X) * y + EndX * Y - EndY * X);
            int len = sqrt((EndX - X) * (EndX - X) + (EndY - Y) * (EndY - Y));
            return len > 0 && dist * dist < 100 * len;
        }

        void Move(int dx, int dy) override {
            GraphicObject::Move(dx, dy);
            EndX += dx;
            EndY += dy;
        }

        std::string GetType() const override { return "Line"; }
    };

    // Класс для прямоугольника
    class RectangleShape : public GraphicObject {
    private:
        int Width, Height;

    public:
        RectangleShape(int x, int y, int width, int height, COLORREF color = RGB(0, 0, 0))
            : GraphicObject(x, y, color), Width(width), Height(height) {}

        void Draw(HDC hdc) override {
            HPEN pen = CreatePen(PS_SOLID, 2, Color);
            HBRUSH brush = CreateHatchBrush(HS_BDIAGONAL, RGB(200, 200, 200));

            HPEN oldPen = (HPEN)SelectObject(hdc, pen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);

            Rectangle(hdc, X, Y, X + Width, Y + Height);

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);
                Rectangle(hdc, X - 5, Y - 5, X + Width + 5, Y + Height + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(pen);
            DeleteObject(brush);
        }

        bool Contains(int x, int y) override {
            return x >= X && x <= X + Width && y >= Y && y <= Y + Height;
        }

        std::string GetType() const override { return "Rectangle"; }
    };

    // Класс для эллипса
    class EllipseShape : public GraphicObject {
    private:
        int Width, Height;

    public:
        EllipseShape(int x, int y, int width, int height, COLORREF color = RGB(0, 0, 0))
            : GraphicObject(x, y, color), Width(width), Height(height) {}

        void Draw(HDC hdc) override {
            HPEN pen = CreatePen(PS_SOLID, 2, Color);
            HBRUSH brush = CreateSolidBrush(RGB(200, 200, 255));

            HPEN oldPen = (HPEN)SelectObject(hdc, pen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);

            Ellipse(hdc, X, Y, X + Width, Y + Height);

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);
                Ellipse(hdc, X - 5, Y - 5, X + Width + 5, Y + Height + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(pen);
            DeleteObject(brush);
        }

        bool Contains(int x, int y) override {
            float dx = (x - (X + Width / 2.0f)) * 2.0f / Width;
            float dy = (y - (Y + Height / 2.0f)) * 2.0f / Height;
            return dx * dx + dy * dy <= 1;
        }

        std::string GetType() const override { return "Ellipse"; }
    };

    // Менеджер для управления объектами
    class ObjectManager {
    private:
        std::vector<GraphicObject*> Objects;
        GraphicObject* SelectedObject;

    public:
        ObjectManager() : SelectedObject(nullptr) {}

        ~ObjectManager() {
            for (auto obj : Objects) {
                delete obj;
            }
        }

        void AddObject(GraphicObject* obj) {
            Objects.push_back(obj);
        }

        void SelectObject(int x, int y) {
            if (SelectedObject) {
                SelectedObject->SetSelected(false);
                SelectedObject = nullptr;
            }

            for (auto it = Objects.rbegin(); it != Objects.rend(); ++it) {
                if ((*it)->Contains(x, y)) {
                    SelectedObject = *it;
                    SelectedObject->SetSelected(true);
                    break;
                }
            }
        }

        void MoveSelected(int dx, int dy) {
            if (SelectedObject) {
                SelectedObject->Move(dx, dy);
            }
        }

        void DrawAll(HDC hdc) {
            for (auto obj : Objects) {
                obj->Draw(hdc);
            }
        }

        void DeleteSelected() {
            if (SelectedObject) {
                for (auto it = Objects.begin(); it != Objects.end(); ++it) {
                    if (*it == SelectedObject) {
                        delete SelectedObject;
                        Objects.erase(it);
                        SelectedObject = nullptr;
                        break;
                    }
                }
            }
        }

        GraphicObject* GetSelected() const { return SelectedObject; }
    };

    // Главный класс редактора
    class GraphicEditor {
    private:
        HWND MainWindow;
        ObjectManager* Manager;
        int CurrentTool;
        bool IsDrawing;
        int StartX, StartY;
        int LastMouseX, LastMouseY;
        bool IsMoving;

        static const int TOOL_SELECT = 0;
        static const int TOOL_LINE = 1;
        static const int TOOL_RECT = 2;
        static const int TOOL_ELLIPSE = 3;

    public:
        GraphicEditor() : Manager(nullptr), CurrentTool(TOOL_SELECT), IsDrawing(false), IsMoving(false) {
            Manager = new ObjectManager();
        }

        ~GraphicEditor() {
            delete Manager;
        }

        void CreateMainWindow(HINSTANCE hInstance, int nCmdShow) {
            WNDCLASSEX wc = {};
            wc.cbSize = sizeof(WNDCLASSEX);
            wc.lpfnWndProc = WindowProc;
            wc.hInstance = hInstance;
            wc.lpszClassName = L"GraphicEditorClass";
            wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
            wc.hCursor = LoadCursor(NULL, IDC_ARROW);

            RegisterClassEx(&wc);

            MainWindow = CreateWindowEx(
                0,
                L"GraphicEditorClass",
                L"Графический Редактор - Аналог Corel Draw",
                WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT, CW_USEDEFAULT,
                1024, 768,
                NULL, NULL, hInstance, this);

            ShowWindow(MainWindow, nCmdShow);
            UpdateWindow(MainWindow);
        }

        void Run() {
            MSG msg;
            while (GetMessage(&msg, NULL, 0, 0)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

    private:
        static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
            GraphicEditor* editor = (GraphicEditor*)GetWindowLongPtr(hwnd, GWLP_USERDATA);

            switch (uMsg) {
            case WM_CREATE: {
                CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
                editor = (GraphicEditor*)cs->lpCreateParams;
                SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)editor);

                // Создание тулбара
                CreateWindow(L"BUTTON", L"Select",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    10, 10, 80, 30, hwnd, (HMENU)1, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Line",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    100, 10, 80, 30, hwnd, (HMENU)2, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Rectangle",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    190, 10, 80, 30, hwnd, (HMENU)3, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Ellipse",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    280, 10, 80, 30, hwnd, (HMENU)4, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Delete",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    380, 10, 80, 30, hwnd, (HMENU)5, GetModuleHandle(NULL), NULL);

                // Создание примеров объектов
                editor->Manager->AddObject(new RectangleShape(100, 100, 150, 100, RGB(255, 0, 0)));
                editor->Manager->AddObject(new EllipseShape(300, 150, 120, 80, RGB(0, 255, 0)));
                editor->Manager->AddObject(new Line(500, 100, 650, 200, RGB(0, 0, 255)));
                break;
            }

            case WM_COMMAND: {
                int id = LOWORD(wParam);
                switch (id) {
                case 1: editor->CurrentTool = GraphicEditor::TOOL_SELECT;
                    SetCursor(LoadCursor(NULL, IDC_ARROW));
                    break;
                case 2: editor->CurrentTool = GraphicEditor::TOOL_LINE;
                    SetCursor(LoadCursor(NULL, IDC_CROSS));
                    break;
                case 3: editor->CurrentTool = GraphicEditor::TOOL_RECT;
                    SetCursor(LoadCursor(NULL, IDC_CROSS));
                    break;
                case 4: editor->CurrentTool = GraphicEditor::TOOL_ELLIPSE;
                    SetCursor(LoadCursor(NULL, IDC_CROSS));
                    break;
                case 5: editor->Manager->DeleteSelected();
                    InvalidateRect(hwnd, NULL, TRUE);
                    break;
                }
                break;
            }

            case WM_LBUTTONDOWN: {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);

                if (editor->CurrentTool == GraphicEditor::TOOL_SELECT) {
                    editor->Manager->SelectObject(x, y);
                    if (editor->Manager->GetSelected()) {
                        editor->IsMoving = true;
                        editor->LastMouseX = x;
                        editor->LastMouseY = y;
                    }
                    InvalidateRect(hwnd, NULL, TRUE);
                }
                else {
                    editor->IsDrawing = true;
                    editor->StartX = x;
                    editor->StartY = y;
                }
                break;
            }

            case WM_MOUSEMOVE: {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);

                if (editor->IsMoving && editor->Manager->GetSelected()) {
                    int dx = x - editor->LastMouseX;
                    int dy = y - editor->LastMouseY;
                    editor->Manager->MoveSelected(dx, dy);
                    editor->LastMouseX = x;
                    editor->LastMouseY = y;
                    InvalidateRect(hwnd, NULL, TRUE);
                }

                if (editor->IsDrawing && editor->CurrentTool != GraphicEditor::TOOL_SELECT) {
                    HDC hdc = GetDC(hwnd);

                    // Рисуем предпросмотр
                    RECT rect;
                    GetClientRect(hwnd, &rect);
                    FillRect(hdc, &rect, (HBRUSH)(COLOR_WINDOW + 1));
                    editor->Manager->DrawAll(hdc);

                    HPEN pen = CreatePen(PS_DOT, 1, RGB(0, 0, 0));
                    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
                    SelectObject(hdc, GetStockObject(NULL_BRUSH));

                    switch (editor->CurrentTool) {
                    case GraphicEditor::TOOL_LINE:
                        MoveToEx(hdc, editor->StartX, editor->StartY, NULL);
                        LineTo(hdc, x, y);
                        break;
                    case GraphicEditor::TOOL_RECT:
                        Rectangle(hdc, editor->StartX, editor->StartY, x, y);
                        break;
                    case GraphicEditor::TOOL_ELLIPSE:
                        Ellipse(hdc, editor->StartX, editor->StartY, x, y);
                        break;
                    }

                    SelectObject(hdc, oldPen);
                    DeleteObject(pen);
                    ReleaseDC(hwnd, hdc);
                }
                break;
            }

            case WM_LBUTTONUP: {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);

                if (editor->IsDrawing && editor->CurrentTool != GraphicEditor::TOOL_SELECT) {
                    int width = x - editor->StartX;
                    int height = y - editor->StartY;

                    if (width != 0 && height != 0) {
                        switch (editor->CurrentTool) {
                        case GraphicEditor::TOOL_LINE:
                            editor->Manager->AddObject(
                                new Line(editor->StartX, editor->StartY, x, y, RGB(0, 0, 0)));
                            break;
                        case GraphicEditor::TOOL_RECT:
                            if (width < 0) {
                                editor->StartX = x;
                                width = -width;
                            }
                            if (height < 0) {
                                editor->StartY = y;
                                height = -height;
                            }
                            editor->Manager->AddObject(
                                new RectangleShape(editor->StartX, editor->StartY, width, height, RGB(0, 0, 0)));
                            break;
                        case GraphicEditor::TOOL_ELLIPSE:
                            if (width < 0) {
                                editor->StartX = x;
                                width = -width;
                            }
                            if (height < 0) {
                                editor->StartY = y;
                                height = -height;
                            }
                            editor->Manager->AddObject(
                                new EllipseShape(editor->StartX, editor->StartY, width, height, RGB(0, 0, 0)));
                            break;
                        }
                    }
                }

                editor->IsDrawing = false;
                editor->IsMoving = false;
                InvalidateRect(hwnd, NULL, TRUE);
                break;
            }

            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hwnd, &ps);

                // Очистка фона
                RECT rect;
                GetClientRect(hwnd, &rect);
                FillRect(hdc, &rect, (HBRUSH)(COLOR_WINDOW + 1));

                // Рисование всех объектов
                editor->Manager->DrawAll(hdc);

                EndPaint(hwnd, &ps);
                break;
            }

            case WM_DESTROY:
                PostQuitMessage(0);
                break;

            default:
                return DefWindowProc(hwnd, uMsg, wParam, lParam);
            }
            return 0;
        }
    };

} // namespace GraphicEditor

#endif