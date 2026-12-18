#define WIN32_LEAN_AND_MEAN
#include "httplib.h"
#include "app.h"
#include <windows.h>
#include <tchar.h>
#include <string>
#include <thread>


using namespace std;
using namespace httplib;

// Definicja identyfikatorów przycisków
constexpr int ID_BTN_SEND			= 101;
constexpr int ID_BTN_HELLO			= 102;
constexpr int ID_BTN_FORWARD		= 103;
constexpr int ID_BTN_BACKWARD		= 104;
constexpr int ID_BTN_LEFT			= 105;
constexpr int ID_BTN_RIGHT			= 106;
constexpr int ID_BTN_UPWARD			= 107;
constexpr int ID_BTN_DOWNWARD		= 108;
constexpr int ID_BTN_NONE			= 109;
constexpr int ID_BTN_PAN_LEFT 		= 110;
constexpr int ID_BTN_PAN_RIGHT		= 111;
constexpr int ID_BTN_PAN_NONE		= 112;
constexpr int ID_BTN_PITCH_UP		= 113;
constexpr int ID_BTN_PITCH_DOWN     = 114;
constexpr int ID_BTN_PITCH_NONE		= 115;
constexpr int ID_BTN_ROLL_LEFT		= 116;
constexpr int ID_BTN_ROLL_RIGHT		= 117;
constexpr int ID_BTN_ROLL_NONE		= 118;
constexpr int ID_BTN_GET_FORCE		= 119;
constexpr int ID_BTN_GET_PAN		= 120;
constexpr int ID_BTN_GET_PITCH		= 121;
constexpr int ID_BTN_GET_ROLL		= 122;
constexpr int ID_BTN_API			= 123;

// Definicja zmiennych slużących do pokazywania statusu i wartości siły, pan, pitch i roll na ekranie
static TCHAR szWindowClass[] = _T("Sterownik");
static TCHAR szTitle[] = _T("Aplikacja sterująca dronem");
static TCHAR g_statusText[256] = _T("Gotowy");
static TCHAR g_forceText[256] = _T("Siła: 0");
static TCHAR g_panText[256] = _T("Pan: 0");
static TCHAR g_pitchText[256] = _T("Pitch: 0");
static TCHAR g_rollText[256] = _T("Roll: 0");

HINSTANCE hInst;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// main 
int WINAPI WinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nCmdShow
)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon(wcex.hInstance, IDI_APPLICATION);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName = NULL;
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon(wcex.hInstance, IDI_APPLICATION);

	if (!RegisterClassEx(&wcex)) {
		MessageBox(nullptr, _T("Call to RegisterClassEx failed!"), _T("Błąd"), MB_ICONERROR);
		return 1;
	}

	hInst = hInstance;

	HWND hWnd = CreateWindowEx(
		WS_EX_OVERLAPPEDWINDOW,
		szWindowClass,
		szTitle,
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT,
		750, 500,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	if (!hWnd) {
		MessageBox(nullptr, _T("Call to CreateWindow failed!"), _T("Błąd"), MB_ICONERROR);
		return 1;
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}



	return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	HDC hdc;
	TCHAR greeting[] = _T("Witaj w programie za pomocą którego będziesz mógł sterować dronem.");

	switch (message)
	{

	case WM_CREATE: {
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Połącz"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 32,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_SEND)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Hello"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			146, 32,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_HELLO)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("API"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			276, 32,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_API)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Get Force"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			536, 32,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_GET_FORCE)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Get Pan"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			536, 74,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_GET_PAN)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Get Pitch"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			536, 116,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_GET_PITCH)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Get Roll"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			536, 158,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_GET_ROLL)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Forward"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 74,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_FORWARD)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Backward"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 116,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_BACKWARD)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Left"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 160,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_LEFT)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Right"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 202,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_RIGHT)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Upward"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 244,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_UPWARD)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Downward"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 286,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_DOWNWARD)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("None"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			16, 328,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_NONE)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Pan left"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			146, 74,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_PAN_LEFT)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Pan right"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			146, 118,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_PAN_RIGHT)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Pan none"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			146, 160,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_PAN_NONE)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Pitch up"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			276, 76,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_PITCH_UP)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Pitch down"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			276, 118,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_PITCH_DOWN)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Pitch none"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			276, 160,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_PITCH_NONE)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Roll left"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			406, 76,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_ROLL_LEFT)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Roll right"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			406, 118,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_ROLL_RIGHT)),
			hInst,
			nullptr
		);
		CreateWindowEx(
			0,
			_T("BUTTON"),
			_T("Roll none"),
			WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
			406, 160,
			120, 32,
			hWnd,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_ROLL_NONE)),
			hInst,
			nullptr
		);
		break;
	}

	case WM_COMMAND: {
		if (HIWORD(wParam) == BN_CLICKED) {
			const int id = LOWORD(wParam);
			switch (id) {
				case ID_BTN_SEND: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Połącz"));
					InvalidateRect(hWnd, nullptr, TRUE);
					thread([hWnd]() {
						Client cli("localhost", 8080);

						if (auto res = cli.Get("/")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break;
				}
				case ID_BTN_FORWARD: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Forward"));
					InvalidateRect(hWnd, nullptr, TRUE);
					thread([hWnd]() {
						Client cli("localhost", 8080);

						if (auto res = cli.Get("/control/forward")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break;
				}
				case ID_BTN_BACKWARD: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Backward"));
					InvalidateRect(hWnd, nullptr, TRUE);
					thread([hWnd]() {
						Client cli("localhost", 8080);

						if (auto res = cli.Get("/control/backward")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break;
				}
				case ID_BTN_LEFT: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Left")); 
					InvalidateRect(hWnd, nullptr, TRUE);
					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/left")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break; 
				}
				case ID_BTN_RIGHT: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Right")); 
					InvalidateRect(hWnd, nullptr, TRUE);
					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/right")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_UPWARD: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Upward"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/upward")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_DOWNWARD:{ 
					_tcscpy_s(g_statusText, _T("Kliknięto: Downward")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/downward")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_NONE: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: None")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/none")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_PAN_LEFT: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Pan left")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/pan/left")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_PAN_RIGHT: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Pan right")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/pan/right")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_PAN_NONE: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Pan none"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/pan/none")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_PITCH_UP: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Pitch up")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/pitch/up")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_PITCH_DOWN: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Pitch down")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/pitch/down")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_PITCH_NONE: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Pitch none")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/pitch/none")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_ROLL_LEFT: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Roll left")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/roll/left")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_ROLL_RIGHT: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Roll right")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/roll/right")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_ROLL_NONE: { 
					_tcscpy_s(g_statusText, _T("Kliknięto: Roll none")); 
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/roll/none")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
					}).detach();
					break; 
				}
				case ID_BTN_GET_FORCE: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Get Force"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/get/force")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_forceText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break;
				}
				case ID_BTN_GET_ROLL: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Get Roll"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/get/roll")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_rollText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break;
				}
				case ID_BTN_GET_PITCH: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Get Pitch"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/get/pitch")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_pitchText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break;
				}
				case ID_BTN_GET_PAN: {
					_tcscpy_s(g_statusText, _T("Kliknięto: Get Pan"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/control/get/pan")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_panText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break;
				}
				case ID_BTN_HELLO: {
					_tcscpy_s(g_statusText, _T("Kliknięto: hello"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/hello")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break;
				}
				case ID_BTN_API: {
					_tcscpy_s(g_statusText, _T("Kliknięto: API"));
					InvalidateRect(hWnd, nullptr, TRUE);

					thread([hWnd]() {
						Client cli("localhost", 8080);
						if (auto res = cli.Get("/api")) {
							wstring body(res->body.begin(), res->body.end());
							wsprintf(g_statusText, _T("Odpowiedź serwera: %s"), body.c_str());
						}
						else {
							wsprintf(g_statusText, _T("Błąd połączenia: %d"), (int)res.error());
						}
						InvalidateRect(hWnd, nullptr, TRUE);
						}).detach();
					break;
				}

				default: break;
			}
			InvalidateRect(hWnd, nullptr, TRUE);
		}
		break;
	}

	case WM_PAINT:
		hdc = BeginPaint(hWnd, &ps);


		TextOut(hdc,
			5, 5,
			greeting, static_cast<int>(_tcslen(greeting)));
		TextOut(hdc,
			5, 380,
			g_statusText, static_cast<int>(_tcslen(g_statusText)));
		TextOut(hdc,
			5, 400,
			g_forceText, static_cast<int>(_tcslen(g_forceText)));
		TextOut(hdc,
			65, 400,
			g_panText, static_cast<int>(_tcslen(g_panText)));
		TextOut(hdc,
			115, 400,
			g_pitchText, static_cast<int>(_tcslen(g_pitchText)));
		TextOut(hdc,
			175, 400,
			g_rollText, static_cast<int>(_tcslen(g_rollText)));

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
		break;
	}

	return 0;
}