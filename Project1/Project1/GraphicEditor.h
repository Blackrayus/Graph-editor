#ifndef GRAPHIC_EDITOR_H
#define GRAPHIC_EDITOR_H

#include <vector>
#include <string>
#include <cmath>
#include <windows.h>
#include <commctrl.h>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "comctl32.lib")

namespace GraphicEditor {

    // ============== БАЗОВЫЙ КЛАСС ГРАФИЧЕСКОГО ОБЪЕКТА ==============
    class GraphicObject {
    protected:
        int X, Y;
        COLORREF Color;
        int PenWidth;
        bool IsSelected;
        bool IsFilled;

    public:
        GraphicObject(int x = 0, int y = 0, COLORREF color = RGB(0, 0, 0), int penWidth = 2)
            : X(x), Y(y), Color(color), PenWidth(penWidth), IsSelected(false), IsFilled(false) {}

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
        void SetPenWidth(int width) { PenWidth = width; }
        void SetFilled(bool filled) { IsFilled = filled; }
        virtual std::string GetType() const = 0;
    };

    // ============== КЛАСС ДЛЯ СВОБОДНОГО РИСОВАНИЯ ==============
    class Freehand : public GraphicObject {
    private:
        std::vector<POINT> Points;

    public:
        Freehand(COLORREF color = RGB(0, 0, 0), int penWidth = 2)
            : GraphicObject(0, 0, color, penWidth) {}

        void AddPoint(int x, int y) {
            Points.push_back({ x, y });
            if (Points.size() == 1) {
                X = x;
                Y = y;
            }
        }

        void Draw(HDC hdc) override {
            if (Points.size() < 2) return;

            HPEN pen = CreatePen(PS_SOLID, PenWidth, Color);
            HPEN oldPen = (HPEN)SelectObject(hdc, pen);

            MoveToEx(hdc, Points[0].x, Points[0].y, NULL);
            for (size_t i = 1; i < Points.size(); i++) {
                LineTo(hdc, Points[i].x, Points[i].y);
            }

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);

                // Рисуем ограничивающий прямоугольник
                int minX = Points[0].x, maxX = Points[0].x;
                int minY = Points[0].y, maxY = Points[0].y;
                for (auto& p : Points) {
                    if (p.x < minX) minX = p.x;
                    if (p.x > maxX) maxX = p.x;
                    if (p.y < minY) minY = p.y;
                    if (p.y > maxY) maxY = p.y;
                }
                Rectangle(hdc, minX - 5, minY - 5, maxX + 5, maxY + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            DeleteObject(pen);
        }

        bool Contains(int x, int y) override {
            // Проверка близости к любой точке линии
            for (auto& p : Points) {
                int dx = p.x - x;
                int dy = p.y - y;
                if (dx * dx + dy * dy < 400) // 20 пикселей
                    return true;
            }
            return false;
        }

        void Move(int dx, int dy) override {
            for (auto& p : Points) {
                p.x += dx;
                p.y += dy;
            }
            X += dx;
            Y += dy;
        }

        std::string GetType() const override { return "Freehand"; }

        void Finish() {
            // Вычисляем центр
            int sumX = 0, sumY = 0;
            for (auto& p : Points) {
                sumX += p.x;
                sumY += p.y;
            }
            X = sumX / Points.size();
            Y = sumY / Points.size();
        }
    };

    // ============== КЛАСС ДЛЯ ЛИНИИ ==============
    class Line : public GraphicObject {
    private:
        int EndX, EndY;

    public:
        Line(int x1, int y1, int x2, int y2, COLORREF color = RGB(0, 0, 0), int penWidth = 2)
            : GraphicObject(x1, y1, color, penWidth), EndX(x2), EndY(y2) {}

        void Draw(HDC hdc) override {
            HPEN pen = CreatePen(PS_SOLID, PenWidth, Color);
            HPEN oldPen = (HPEN)SelectObject(hdc, pen);

            MoveToEx(hdc, X, Y, NULL);
            LineTo(hdc, EndX, EndY);

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);
                Rectangle(hdc, min(X, EndX) - 5, min(Y, EndY) - 5,
                    max(X, EndX) + 5, max(Y, EndY) + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            DeleteObject(pen);
        }

        bool Contains(int x, int y) override {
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

    // ============== КЛАСС ДЛЯ ПРЯМОУГОЛЬНИКА ==============
    class RectangleShape : public GraphicObject {
    private:
        int Width, Height;

    public:
        RectangleShape(int x, int y, int width, int height, COLORREF color = RGB(0, 0, 0), int penWidth = 2)
            : GraphicObject(x, y, color, penWidth), Width(width), Height(height) {}

        void Draw(HDC hdc) override {
            HPEN pen = CreatePen(PS_SOLID, PenWidth, Color);
            HPEN oldPen = (HPEN)SelectObject(hdc, pen);

            HBRUSH brush = NULL;
            HBRUSH oldBrush = NULL;
            if (IsFilled) {
                brush = CreateSolidBrush(Color);
                oldBrush = (HBRUSH)SelectObject(hdc, brush);
            }
            else {
                SelectObject(hdc, GetStockObject(NULL_BRUSH));
            }

            Rectangle(hdc, X, Y, X + Width, Y + Height);

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);
                Rectangle(hdc, X - 5, Y - 5, X + Width + 5, Y + Height + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            if (IsFilled && brush) {
                SelectObject(hdc, oldBrush);
                DeleteObject(brush);
            }
            DeleteObject(pen);
        }

        bool Contains(int x, int y) override {
            return x >= X && x <= X + Width && y >= Y && y <= Y + Height;
        }

        std::string GetType() const override { return "Rectangle"; }
    };

    // ============== КЛАСС ДЛЯ ЭЛЛИПСА ==============
    class EllipseShape : public GraphicObject {
    private:
        int Width, Height;

    public:
        EllipseShape(int x, int y, int width, int height, COLORREF color = RGB(0, 0, 0), int penWidth = 2)
            : GraphicObject(x, y, color, penWidth), Width(width), Height(height) {}

        void Draw(HDC hdc) override {
            HPEN pen = CreatePen(PS_SOLID, PenWidth, Color);
            HPEN oldPen = (HPEN)SelectObject(hdc, pen);

            HBRUSH brush = NULL;
            HBRUSH oldBrush = NULL;
            if (IsFilled) {
                brush = CreateSolidBrush(Color);
                oldBrush = (HBRUSH)SelectObject(hdc, brush);
            }
            else {
                SelectObject(hdc, GetStockObject(NULL_BRUSH));
            }

            Ellipse(hdc, X, Y, X + Width, Y + Height);

            if (IsSelected) {
                HPEN dashPen = CreatePen(PS_DASH, 1, RGB(0, 0, 255));
                SelectObject(hdc, dashPen);
                Ellipse(hdc, X - 5, Y - 5, X + Width + 5, Y + Height + 5);
                DeleteObject(dashPen);
            }

            SelectObject(hdc, oldPen);
            if (IsFilled && brush) {
                SelectObject(hdc, oldBrush);
                DeleteObject(brush);
            }
            DeleteObject(pen);
        }

        bool Contains(int x, int y) override {
            float dx = (x - (X + Width / 2.0f)) * 2.0f / Width;
            float dy = (y - (Y + Height / 2.0f)) * 2.0f / Height;
            return dx * dx + dy * dy <= 1;
        }

        std::string GetType() const override { return "Ellipse"; }
    };

    // ============== МЕНЕДЖЕР ОБЪЕКТОВ ==============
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
        std::vector<GraphicObject*>& GetObjects() { return Objects; }
    };

    // ============== ГЛАВНЫЙ КЛАСС РЕДАКТОРА ==============
    class GraphicEditor {
    private:
        HWND MainWindow;
        ObjectManager* Manager;
        int CurrentTool;
        bool IsDrawing;
        int StartX, StartY;
        int LastMouseX, LastMouseY;
        bool IsMoving;
        Freehand* CurrentFreehand;
        COLORREF CurrentColor;
        int CurrentPenWidth;
        bool IsFilled;

        static const int TOOL_SELECT = 0;
        static const int TOOL_FREEHAND = 1;
        static const int TOOL_LINE = 2;
        static const int TOOL_RECT = 3;
        static const int TOOL_ELLIPSE = 4;

    public:
        GraphicEditor() : Manager(nullptr), CurrentTool(TOOL_SELECT),
            IsDrawing(false), IsMoving(false),
            CurrentFreehand(nullptr), CurrentColor(RGB(0, 0, 0)),
            CurrentPenWidth(2), IsFilled(false) {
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
                L"Графический Редактор - Свободное рисование",
                WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT, CW_USEDEFAULT,
                1200, 800,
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

                // Создание кнопок тулбара
                CreateWindow(L"BUTTON", L"Select",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    10, 10, 80, 30, hwnd, (HMENU)1, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Pen",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    100, 10, 80, 30, hwnd, (HMENU)2, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Line",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    190, 10, 80, 30, hwnd, (HMENU)3, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Rectangle",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    280, 10, 80, 30, hwnd, (HMENU)4, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Ellipse",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    370, 10, 80, 30, hwnd, (HMENU)5, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Delete",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    470, 10, 80, 30, hwnd, (HMENU)6, GetModuleHandle(NULL), NULL);

                // Кнопки цвета
                CreateWindow(L"BUTTON", L"Red",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    570, 10, 60, 30, hwnd, (HMENU)100, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Green",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    635, 10, 60, 30, hwnd, (HMENU)101, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Blue",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    700, 10, 60, 30, hwnd, (HMENU)102, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"Black",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    765, 10, 60, 30, hwnd, (HMENU)103, GetModuleHandle(NULL), NULL);

                // Кнопки толщины пера
                CreateWindow(L"BUTTON", L"1px",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    840, 10, 40, 30, hwnd, (HMENU)200, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"3px",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    885, 10, 40, 30, hwnd, (HMENU)201, GetModuleHandle(NULL), NULL);
                CreateWindow(L"BUTTON", L"5px",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    930, 10, 40, 30, hwnd, (HMENU)202, GetModuleHandle(NULL), NULL);

                // Кнопка заливки
                CreateWindow(L"BUTTON", L"Fill",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    985, 10, 60, 30, hwnd, (HMENU)300, GetModuleHandle(NULL), NULL);

                // Создание примеров объектов
                editor->Manager->AddObject(new RectangleShape(100, 80, 150, 100, RGB(255, 0, 0), 2));
                editor->Manager->AddObject(new EllipseShape(300, 80, 120, 80, RGB(0, 200, 0), 2));
                editor->Manager->AddObject(new Line(500, 80, 650, 160, RGB(0, 0, 255), 3));
                break;
            }

            case WM_COMMAND: {
                int id = LOWORD(wParam);

                // Инструменты
                if (id >= 1 && id <= 5) {
                    editor->CurrentTool = id - 1;
                    if (editor->CurrentTool == GraphicEditor::TOOL_SELECT)
                        SetCursor(LoadCursor(NULL, IDC_ARROW));
                    else
                        SetCursor(LoadCursor(NULL, IDC_CROSS));
                }

                // Удаление
                if (id == 6) {
                    editor->Manager->DeleteSelected();
                    InvalidateRect(hwnd, NULL, TRUE);
                }

                // Цвета
                switch (id) {
                case 100: editor->CurrentColor = RGB(255, 0, 0); break;
                case 101: editor->CurrentColor = RGB(0, 255, 0); break;
                case 102: editor->CurrentColor = RGB(0, 0, 255); break;
                case 103: editor->CurrentColor = RGB(0, 0, 0); break;
                }

                // Толщина
                switch (id) {
                case 200: editor->CurrentPenWidth = 1; break;
                case 201: editor->CurrentPenWidth = 3; break;
                case 202: editor->CurrentPenWidth = 5; break;
                }

                // Заливка
                if (id == 300) {
                    editor->IsFilled = !editor->IsFilled;
                    if (editor->Manager->GetSelected()) {
                        editor->Manager->GetSelected()->SetFilled(editor->IsFilled);
                        InvalidateRect(hwnd, NULL, TRUE);
                    }
                }
                break;
            }

            case WM_LBUTTONDOWN: {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam) - 50; // Учитываем тулбар
                if (y < 0) break;

                if (editor->CurrentTool == GraphicEditor::TOOL_SELECT) {
                    editor->Manager->SelectObject(x, y);
                    if (editor->Manager->GetSelected()) {
                        editor->IsMoving = true;
                        editor->LastMouseX = x;
                        editor->LastMouseY = y;
                    }
                    InvalidateRect(hwnd, NULL, TRUE);
                }
                else if (editor->CurrentTool == GraphicEditor::TOOL_FREEHAND) {
                    editor->IsDrawing = true;
                    editor->CurrentFreehand = new Freehand(editor->CurrentColor, editor->CurrentPenWidth);
                    editor->CurrentFreehand->AddPoint(x, y);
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
                int y = HIWORD(lParam) - 50;
                if (y < 0) break;

                if (editor->IsMoving && editor->Manager->GetSelected()) {
                    int dx = x - editor->LastMouseX;
                    int dy = y - editor->LastMouseY;
                    editor->Manager->MoveSelected(dx, dy);
                    editor->LastMouseX = x;
                    editor->LastMouseY = y;
                    InvalidateRect(hwnd, NULL, TRUE);
                }

                if (editor->IsDrawing) {
                    if (editor->CurrentTool == GraphicEditor::TOOL_FREEHAND) {
                        if (editor->CurrentFreehand) {
                            editor->CurrentFreehand->AddPoint(x, y);
                            InvalidateRect(hwnd, NULL, TRUE);
                        }
                    }
                    else {
                        // Предпросмотр для других инструментов
                        HDC hdc = GetDC(hwnd);
                        RECT rect;
                        GetClientRect(hwnd, &rect);
                        FillRect(hdc, &rect, (HBRUSH)(COLOR_WINDOW + 1));
                        editor->Manager->DrawAll(hdc);

                        if (editor->CurrentFreehand) {
                            editor->CurrentFreehand->Draw(hdc);
                        }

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
                }
                break;
            }

            case WM_LBUTTONUP: {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam) - 50;
                if (y < 0) break;

                if (editor->IsDrawing) {
                    if (editor->CurrentTool == GraphicEditor::TOOL_FREEHAND) {
                        if (editor->CurrentFreehand) {
                            editor->CurrentFreehand->Finish();
                            editor->Manager->AddObject(editor->CurrentFreehand);
                            editor->CurrentFreehand = nullptr;
                        }
                    }
                    else {
                        int width = x - editor->StartX;
                        int height = y - editor->StartY;

                        if (width != 0 && height != 0) {
                            GraphicObject* obj = nullptr;
                            switch (editor->CurrentTool) {
                            case GraphicEditor::TOOL_LINE:
                                obj = new Line(editor->StartX, editor->StartY, x, y,
                                    editor->CurrentColor, editor->CurrentPenWidth);
                                break;
                            case GraphicEditor::TOOL_RECT:
                                if (width < 0) { editor->StartX = x; width = -width; }
                                if (height < 0) { editor->StartY = y; height = -height; }
                                obj = new RectangleShape(editor->StartX, editor->StartY, width, height,
                                    editor->CurrentColor, editor->CurrentPenWidth);
                                break;
                            case GraphicEditor::TOOL_ELLIPSE:
                                if (width < 0) { editor->StartX = x; width = -width; }
                                if (height < 0) { editor->StartY = y; height = -height; }
                                obj = new EllipseShape(editor->StartX, editor->StartY, width, height,
                                    editor->CurrentColor, editor->CurrentPenWidth);
                                break;
                            }
                            if (obj) {
                                obj->SetFilled(editor->IsFilled);
                                editor->Manager->AddObject(obj);
                            }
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

                RECT rect;
                GetClientRect(hwnd, &rect);
                FillRect(hdc, &rect, (HBRUSH)(COLOR_WINDOW + 1));

                // Рисуем все объекты
                editor->Manager->DrawAll(hdc);

                // Рисуем текущий объект свободного рисования
                if (editor->CurrentFreehand && editor->IsDrawing) {
                    editor->CurrentFreehand->Draw(hdc);
                }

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