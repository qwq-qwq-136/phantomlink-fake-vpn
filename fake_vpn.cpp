// ==========================================================================
//  幻连 VPN（演示版） PhantomLink VPN - DEMO
//  纯 C++ / Win32 / GDI+ 编写的"假 VPN"图形界面程序。
//  本程序不包含任何网络相关代码（无 socket / wininet / winhttp / curl），
//  所有节点、IP、延迟、速率、日志均由本地随机数生成，仅用于界面演示。
//  编译： cl /EHsc /O2 /utf-8 fake_vpn.cpp /link /SUBSYSTEM:WINDOWS
// ==========================================================================
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <strsafe.h>
#include <string>
#include <vector>
#include <map>
#include <random>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <commdlg.h>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")

using namespace Gdiplus;

// ---------------------------------------------------------- 基础常量
static const int   WIN_W  = 900;
static const int   WIN_H  = 620;
static const float TOPBAR = 58.0f;
static const float BOTBAR = 56.0f;
static const float RADIUS = 16.0f;

enum HitId {
    ID_NONE = 0,
    ID_MIN = 1, ID_CLOSE = 2,
    ID_TAB0 = 10,
    ID_CONNECT = 30, ID_RECONNECT = 31, ID_SPEEDTEST = 32,
    ID_ROTATE = 33, ID_CLEARLOG = 34, ID_CONNECT2 = 35,
    ID_SRV_BASE = 100, ID_SRV_UP = 140, ID_SRV_DOWN = 141,
    ID_SRV_CONNECT = 142, ID_SRV_FAV = 143,
    ID_PROTO_BASE = 200, ID_PORT_DN = 220, ID_PORT_UP = 221, ID_PORT_EDIT = 225,
    ID_MTU_DN = 222, ID_MTU_UP = 223, ID_MTU_KNOB = 224, ID_DNS_BASE = 240,
    ID_OBF_BASE = 250,
    ID_TGL_BASE = 300, ID_THEME_BASE = 350,
    ID_COPYIP = 360, ID_NEWIP = 361,
    ID_LOGCOPY = 370, ID_LOGUP = 371, ID_LOGDOWN = 372,
    ID_PICKCOLOR = 400, ID_RESETCOLOR = 401, ID_CUSTOMSEL = 402,
};

struct Hit { RectF rc; int id; };

// ---------------------------------------------------------- 主题
struct Theme {
    const wchar_t* name;
    int bgTop, bgBot, panel, panelHi, accent, accent2, ok, warn, text, sub, border;
};
static Theme kThemes[] = {
    { L"深海蓝", 0x0B1220, 0x14243C, 0x18293F, 0x21385A, 0x2E9BFF, 0x19E3C6, 0x33D17A, 0xFFB020, 0xF2F6FF, 0x93A6C0, 0x2A3F5E },
    { L"暮光紫", 0x140C24, 0x2A1846, 0x22163A, 0x33224F, 0xB26CFF, 0xFF5FA8, 0x7CE7B0, 0xFFD166, 0xF6F1FF, 0xA99BC6, 0x402A63 },
    { L"翡翠绿", 0x07160F, 0x103024, 0x143427, 0x1D4938, 0x27D97A, 0xC6F04B, 0x38E1A0, 0xFFC44D, 0xEEFFF6, 0x8FB3A0, 0x255945 },
    { L"落日橙", 0x1A0D0A, 0x3A1B14, 0x2C1712, 0x43241B, 0xFF7A45, 0xFFCB47, 0x59E39A, 0xFF9E9E, 0xFFF3EC, 0xC29B8B, 0x5A3125 },
    { L"樱花粉", 0x1B0B14, 0x3A1430, 0x2E1226, 0x45203A, 0xFF7BAC, 0xFFD1E8, 0x6BE3B0, 0xFFC44D, 0xFFF0F6, 0xC79AB2, 0x5C2C48 },
    { L"石墨灰", 0x0D0F12, 0x1B2027, 0x1A1F26, 0x252C36, 0x9FB4CC, 0xD8E4F0, 0x53D6A2, 0xE8B85C, 0xF0F4F8, 0x8C97A5, 0x313A46 },
    { L"海洋青", 0x04121A, 0x0B2E3E, 0x0E2A36, 0x154050, 0x22C7E8, 0x6FF2C8, 0x3FE0A0, 0xFFC24D, 0xECFAFF, 0x82A7B6, 0x1D4E60 },
    { L"霓虹夜", 0x0A0614, 0x1E0B33, 0x180A2B, 0x271445, 0xFF3DCF, 0x3DF5FF, 0x8DFF3D, 0xFFD93D, 0xFBEEFF, 0xA88CC6, 0x3A1C5C },
};
static const int kThemeCount = (int)(sizeof(kThemes) / sizeof(kThemes[0]));

// ---------------------------------------------------------- 颜色工具
static int ClampC(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static int Blend(int c, int t, double a) {
    int r = (c >> 16) & 255, gg = (c >> 8) & 255, b = c & 255;
    int R = (t >> 16) & 255, G = (t >> 8) & 255, B = t & 255;
    return (ClampC((int)(r + (R - r) * a)) << 16) | (ClampC((int)(gg + (G - gg) * a)) << 8) | ClampC((int)(b + (B - b) * a));
}
static double Lum01(int c) { return (((c >> 16) & 255) * 0.299 + ((c >> 8) & 255) * 0.587 + (c & 255) * 0.114) / 255.0; }

// 用选中的一个主色推导出整套深/亮配色
static void BuildThemeFrom(Theme& out, const wchar_t* name, int base) {
    bool light = Lum01(base) > 0.58;
    int deep = light ? Blend(base, 0x0B1018, 0.93) : Blend(base, 0x070B12, 0.90);
    out.name = name;
    out.bgTop   = Blend(deep, 0x000000, 0.25);
    out.bgBot   = Blend(deep, base, light ? 0.30 : 0.20);
    out.panel   = Blend(deep, base, light ? 0.16 : 0.10);
    out.panelHi = Blend(deep, base, light ? 0.26 : 0.18);
    out.accent  = light ? Blend(base, 0x14284A, 0.45) : base;
    out.accent2 = Blend(out.accent, 0xFFFFFF, 0.35);
    out.ok      = Blend(out.accent, 0x2BE08A, 0.62);
    out.warn    = Blend(out.accent, 0xFFB020, 0.68);
    out.text    = Blend(deep, 0xFFFFFF, light ? 0.80 : 0.93);
    out.sub     = Blend(out.text, out.bgBot, 0.50);
    out.border  = Blend(out.panelHi, 0xFFFFFF, 0.10);
}

static Theme g_customTheme;
static bool  g_customThemeValid = false;
static bool  g_usingCustom = false;
static int   g_customBase = 0x2E9BFF;

// ---------------------------------------------------------- 假节点数据
struct Server { const wchar_t* name; const wchar_t* region; int ping; int load; int color; };
static const Server kServers[] = {
    { L"东京 · 极速 01",   L"日本 JP",      26,  41, 0xFF6B8B },
    { L"大阪 · 负载均衡",  L"日本 JP",      34,  58, 0xFF9E64 },
    { L"首尔 · 智慧线",    L"韩国 KR",      41,  33, 0xFFD166 },
    { L"新加坡 · 狮城 02", L"新加坡 SG",    68,  22, 0x7CFF89 },
    { L"中国香港 · 紫荆",  L"中国 HK",      22,  47, 0x4DF0D6 },
    { L"台北 · 玉山",      L"中国 TW",      30,  61, 0x57B8FF },
    { L"洛杉矶 · 天使 03", L"美国 US",     143,  29, 0x8E7CFF },
    { L"硅谷 · 湾区专线",  L"美国 US",     151,  44, 0xC77DFF },
    { L"法兰克福 · 欧陆",  L"德国 DE",     176,  36, 0xFF7ADF },
    { L"伦敦 · 金丝雀",    L"英国 UK",     188,  51, 0xFF5FA8 },
    { L"悉尼 · 南十字",    L"澳大利亚 AU", 197,  18, 0x45E1FF },
    { L"圣保罗 · 桑巴",    L"巴西 BR",     268,  27, 0x63F2A4 },
};
static const int kServerCount = (int)(sizeof(kServers) / sizeof(kServers[0]));

// 彩蛋：星际节点 —— 轮换节点时有几率跳到这里，同样是纯界面假数据
static const Server kCosmic[] = {
    { L"月球 · 广寒宫 01",   L"月球 MOON",      1310, 3, 0xD8E4FF },
    { L"火星 · 奥林帕斯",    L"火星 MARS",      42900, 7, 0xFF7A4D },
    { L"水星 · 晨昏线",      L"水星 MERCURY",   92000, 2, 0xC9C2B8 },
    { L"金星 · 硫酸云",      L"金星 VENUS",     148000, 12, 0xFFCC66 },
    { L"地球 · 本星回环",    L"地球 EARTH",     40000, 5, 0x57B8FF },
    { L"木星 · 大红斑",      L"木星 JUPITER",   628700, 9, 0xE8A15C },
    { L"土星 · 光环中继",    L"土星 SATURN",    1275000, 4, 0xF2D9A0 },
    { L"天王星 · 侧滚站",    L"天王星 URANUS",  2720000, 1, 0x9FE8F5 },
    { L"海王星 · 超音风",    L"海王星 NEPTUNE", 4350000, 2, 0x6C8CFF },
};
static const int kCosmicCount = (int)(sizeof(kCosmic) / sizeof(kCosmic[0]));

static const wchar_t* kProtocols[] = { L"WireGuard", L"OpenVPN UDP", L"IKEv2", L"VMess", L"Shadowsocks", L"Hysteria2" };
static const int kProtoCount = 6;
static const wchar_t* kDnsList[] = { L"自动", L"阿里 DNS", L"腾讯 DNS", L"Cloudflare", L"Google" };
static const int kDnsCount = 5;
static const wchar_t* kObfList[] = { L"none", L"tls", L"websocket", L"quic" };
static const int kObfCount = 4;
static const wchar_t* kToggleNames[] = {
    L"开机自动启动", L"断线自动重连", L"DNS 防泄漏", L"禁用 IPv6",
    L"智能分流模式", L"网络熔断开关", L"隐藏后台进程", L"桌面悬浮球",
    L"局域网设备共享", L"测速结果自动上报",
};
static const int kToggleCount = 10;
static const wchar_t* kTabNames[] = { L"主页", L"节点", L"协议", L"设置", L"日志" };
static const int kTabCount = 5;

// ---------------------------------------------------------- 全局状态
static HWND      g_hwnd = NULL;
static ULONG_PTR g_gdipToken = 0;
static HICON     g_hIcon = NULL;
static std::vector<Hit>      g_hits;
static std::vector<float>    g_hist;
static std::vector<std::wstring> g_logs;
static std::mt19937* g_rng = NULL;

static int  g_themeIdx = 0, g_tab = 0, g_selServer = 4, g_srvTop = 0;
static int  g_proto = 0, g_dns = 0, g_port = 443, g_mtu = 1420;
static int  g_obf = 1;                   // 混淆方式选中项，默认 tls
static bool g_portEdit = false;          // 端口框是否处于键盘输入状态
static std::wstring g_portBuf;           // 输入中的端口数字
static int  g_tick = 0, g_uptime = 0, g_logTop = 0;
static bool g_connected = false, g_connecting = false, g_speedTesting = false;
static float g_connectProgress = 0.0f, g_speedTestPhase = 0.0f, g_ring = 0.0f;
static double g_down = 0.0, g_up = 0.0;
static unsigned long long g_bytesDown = 0, g_bytesUp = 0;
static std::wstring g_vip = L"未分配";
static std::wstring g_country = L"--";
static int          g_cosmicIdx = -1;    // >=0 表示当前处于星际节点（彩蛋）
static std::wstring g_statusText;        // 非空时覆盖主页状态文案（彩蛋用）
static int          g_statusTicks = 0;   // 状态覆盖剩余 tick 数
static int          g_statusColor = 0;   // 状态覆盖文字颜色
static bool         g_negFailPending = false; // 本次握手安排翻车（彩蛋）
static int          g_negFailAt = 0;     // 翻车发生的进度百分比
static bool g_toggles[kToggleCount] = { true, true, true, false, true, false, false, true, false, false };
static float g_dragActive = -1.0f;
static COLORREF g_custColors[16];

// ---------------------------------------------------------- 小工具
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }

static Color Hex(int rgb, int a = 255) {
    return Color((BYTE)a, (BYTE)((rgb >> 16) & 0xFF), (BYTE)((rgb >> 8) & 0xFF), (BYTE)(rgb & 0xFF));
}
static const Theme& TH() { return g_usingCustom ? g_customTheme : kThemes[g_themeIdx]; }
static Color Alpha(Color c, int a) { return Color((BYTE)a, c.GetRed(), c.GetGreen(), c.GetBlue()); }

static std::wstring Fmt(const wchar_t* fmt, ...) {
    wchar_t buf[640];
    va_list ap; va_start(ap, fmt);
    StringCchVPrintfW(buf, 640, fmt, ap);
    va_end(ap);
    return std::wstring(buf);
}
static float RndF(float lo, float hi) { std::uniform_real_distribution<float> d(lo, hi); return d(*g_rng); }
static int   RndI(int lo, int hi)    { std::uniform_int_distribution<int> d(lo, hi);   return d(*g_rng); }

// 当前选中节点：星际彩蛋节点或地面假节点，统一从这里取，避免各处漏判
static const Server& CurSrv() {
    if (g_cosmicIdx >= 0 && g_cosmicIdx < kCosmicCount) return kCosmic[g_cosmicIdx];
    return kServers[g_selServer];
}
static std::wstring PingText(int ms) {
    if (ms < 1000)     return Fmt(L"%d ms", ms);
    if (ms < 60000)    return Fmt(L"%.1f s", ms / 1000.0);
    if (ms < 3600000)  return Fmt(L"%.1f 分钟", ms / 60000.0);
    return Fmt(L"%.1f 小时", ms / 3600000.0);
}
static void SetStatusText(const wchar_t* s, int ticks, int color) {
    g_statusText = s; g_statusTicks = ticks; g_statusColor = color;
}

static Font* GetFont(float size, bool bold) {
    static std::map<std::pair<float, bool>, Font*> cache;
    std::pair<float, bool> key(size, bold);
    std::map<std::pair<float, bool>, Font*>::iterator it = cache.find(key);
    if (it != cache.end()) return it->second;
    Font* f = new Font(L"Microsoft YaHei UI", size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    if (f->GetLastStatus() != Ok) {
        delete f;
        f = new Font(L"Segoe UI", size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    }
    cache[key] = f;
    return f;
}
static Font* GetMono(float size) {
    static std::map<float, Font*> cache;
    std::map<float, Font*>::iterator it = cache.find(size);
    if (it != cache.end()) return it->second;
    Font* f = new Font(L"Consolas", size, FontStyleRegular, UnitPixel);
    cache[size] = f;
    return f;
}

// align: 0左 1中 2右   valign: 0上 1中 2下
static void DrawStr(Graphics& g, const std::wstring& s, Font* f, const RectF& r,
                    Color c, int align = 0, int valign = 1) {
    StringFormat sf;
    sf.SetAlignment(align == 0 ? StringAlignmentNear : (align == 1 ? StringAlignmentCenter : StringAlignmentFar)); sf.SetLineAlignment(valign == 0 ? StringAlignmentNear : (valign == 1 ? StringAlignmentCenter : StringAlignmentFar));
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    SolidBrush br(c);
    g.DrawString(s.c_str(), (INT)s.size(), f, r, &sf, &br);
}

static void RoundPath(GraphicsPath& p, float x, float y, float w, float h, float rad) {
    if (w <= 0 || h <= 0) return;
    float d = rad * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}
static void FillRound(Graphics& g, const RectF& r, float rad, Color c) {
    if (c.GetA() == 0) return;
    GraphicsPath p; RoundPath(p, r.X, r.Y, r.Width, r.Height, rad);
    SolidBrush br(c); g.FillPath(&br, &p);
}
static void StrokeRound(Graphics& g, const RectF& r, float rad, Color c, float w) {
    GraphicsPath p; RoundPath(p, r.X, r.Y, r.Width, r.Height, rad);
    Pen pen(c, w); pen.SetLineJoin(LineJoinRound); g.DrawPath(&pen, &p);
}
static void FillGrad(Graphics& g, const RectF& r, float rad, int c1, int c2, bool vert) {
    GraphicsPath p; RoundPath(p, r.X, r.Y, r.Width, r.Height, rad);
    LinearGradientBrush lb(r, Hex(c1), Hex(c2), vert ? LinearGradientModeVertical : LinearGradientModeHorizontal);
    g.FillPath(&lb, &p);
}

// 统一浮点入口，避免 GDI+ int/REAL 重载歧义
static void FillRectF(Graphics& g, const Brush* b, REAL x, REAL y, REAL w, REAL h) { g.FillRectangle(b, x, y, w, h); }
static void FillEllF (Graphics& g, const Brush* b, REAL x, REAL y, REAL w, REAL h) { g.FillEllipse(b, x, y, w, h); }
static void DrawLineF(Graphics& g, const Pen* p, REAL a, REAL b, REAL c, REAL d) { g.DrawLine(p, a, b, c, d); }

static void AddHit(float x, float y, float w, float h, int id) {
    Hit hh; hh.rc = RectF(x, y, w, h); hh.id = id; g_hits.push_back(hh);
}
static const Hit* HitTest(float mx, float my) {
    for (size_t i = g_hits.size(); i-- > 0;) {
        const Hit& h = g_hits[i];
        if (mx >= h.rc.X && mx < h.rc.GetRight() && my >= h.rc.Y && my < h.rc.GetBottom())
            return &h;
    }
    return NULL;
}
static bool IsHover(int id, float mx, float my) {
    const Hit* h = HitTest(mx, my);
    return h && h->id == id;
}

// ---------------------------------------------------------- 日志 / 格式化
static std::wstring Stamp() {
    SYSTEMTIME st; GetLocalTime(&st);
    return Fmt(L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
}
static void Log(const std::wstring& s) {
    g_logs.push_back(Stamp() + L"  " + s);
    if (g_logs.size() > 400) g_logs.erase(g_logs.begin());
    g_logTop = (int)g_logs.size();
}
static std::wstring MakeFakeIP() { return Fmt(L"10.%d.%d.%d", RndI(0, 255), RndI(0, 255), RndI(0, 255)); }
static std::wstring BytesToStr(unsigned long long v) {
    if (v < 1024ULL) return Fmt(L"%llu B", v);
    if (v < 1048576ULL) return Fmt(L"%.1f KB", v / 1024.0);
    if (v < 1073741824ULL) return Fmt(L"%.1f MB", v / 1048576.0);
    return Fmt(L"%.2f GB", v / 1073741824.0);
}
static std::wstring SecToStr(int s) {
    return Fmt(L"%02d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
}

// ---------------------------------------------------------- 动作
static void StartConnect() {
    if (g_connected || g_connecting) return;
    g_connecting = true; g_connectProgress = 0.0f;
    Log(Fmt(L"正在与「%s」进行隧道握手…（纯界面动画）", CurSrv().name));
    Log(L"协商密钥套件 ChaCha20-Poly1305（本地模拟）");
    if (g_negFailPending) {          // “重新协商”彩蛋：本次握手安排在中途翻车
        g_negFailPending = false;
        g_negFailAt = RndI(62, 96);
        Log(Fmt(L"重新协商第 %d 轮，信号有点飘…", RndI(2, 9)));
    }
}
static void DoDisconnect() {
    g_negFailAt = 0; g_negFailPending = false;
    g_statusText.clear(); g_statusTicks = 0;
    if (g_connecting) { g_connecting = false; g_connectProgress = 0; Log(L"握手已取消"); return; }
    if (!g_connected) return;
    g_connected = false; g_down = 0; g_up = 0; g_country = L"--"; g_vip = L"未分配";
    Log(L"隧道已关闭 —— 其实从头到尾都没有真的连接过任何东西");
}
static void ToggleConnect() {
    if (g_connected || g_connecting) DoDisconnect(); else StartConnect();
}
static void StartSpeedTest() {
    if (g_speedTesting) return;
    g_speedTesting = true; g_speedTestPhase = 0.0f;
    Log(L"开始测速（数值由随机数生成，不是真实测量）");
}

// ---------------------------------------------------------- 通用控件绘制
static Color BtnColor(bool hover, int base) {
    Color c = Hex(base);
    if (!hover) return Alpha(c, (int)(c.GetA() * 0.9f));
    return Color(255,
                 (BYTE)imin(255, (int)c.GetRed() + 26),
                 (BYTE)imin(255, (int)c.GetGreen() + 26),
                 (BYTE)imin(255, (int)c.GetBlue() + 26));
}

static void DrawButton(Graphics& g, float x, float y, float w, float h, const std::wstring& label,
                       int id, int c1, int c2, bool hover, bool solid = true, float fs = 13.5f,
                       float rad = 10.0f, int ghostColor = 0) {
    RectF r(x, y, w, h);
    if (solid) {
        GraphicsPath p; RoundPath(p, x, y, w, h, rad);
        LinearGradientBrush lb(r, BtnColor(hover, c1), BtnColor(hover, c2), LinearGradientModeVertical);
        g.FillPath(&lb, &p);
        if (hover) StrokeRound(g, r, rad, Hex(0xFFFFFF, 95), 1.2f);
        DrawStr(g, label, GetFont(fs, true), r, Hex(0xFFFFFF), 1, 1);
    } else {
        FillRound(g, r, rad, Alpha(Hex(ghostColor ? ghostColor : TH().panelHi), hover ? 52 : 30));
        StrokeRound(g, r, rad, Hex(ghostColor ? ghostColor : TH().border, hover ? 205 : 130), 1.2f);
        DrawStr(g, label, GetFont(fs, false), r, Hex(hover ? TH().accent : TH().text), 1, 1);
    }
    AddHit(x, y, w, h, id);
}

static void DrawChip(Graphics& g, float x, float y, float w, float h, const std::wstring& label,
                     int id, bool selected, int dotColor, bool hover) {
    RectF r(x, y, w, h);
    float tw = dotColor ? (w - 38) : (w - 20);
    if (selected) {
        FillGrad(g, r, 9, TH().accent, TH().accent2, false);
        DrawStr(g, label, GetFont(12.0f, true), RectF(x + 14, y, tw, h + 1), Hex(0xFFFFFF), 0, 1);
    } else {
        FillRound(g, r, 9, Hex(TH().panel, hover ? 230 : 195));
        StrokeRound(g, r, 9, Hex(TH().border, hover ? 210 : 135), 1.1f);
        DrawStr(g, label, GetFont(12.0f, false), RectF(x + 14, y, tw, h + 1), Hex(TH().text), 0, 1);
    }
    if (dotColor) { SolidBrush b(Hex(dotColor)); FillEllF(g, &b, x + w - 22, y + h / 2 - 4, 8, 8); }
    AddHit(x, y, w, h, id);
}

static void DrawToggle(Graphics& g, float x, float y, bool on, int id, bool hover) {
    float w = 46, h = 24;
    RectF r(x, y, w, h);
    int col = on ? TH().ok : TH().border;
    FillGrad(g, r, h / 2, col, on ? TH().accent2 : col, false);
    if (hover) StrokeRound(g, r, h / 2, Hex(0xFFFFFF, 95), 1.2f);
    float kd = h - 6;
    float kx = on ? (x + w - kd - 3) : (x + 3);
    SolidBrush wh(Hex(0xFFFFFF, 245));
    FillEllF(g, &wh, kx, y + 3, kd, kd);
    AddHit(x - 130, y - 9, w + 140, h + 18, id);
}

static void DrawPanel(Graphics& g, float x, float y, float w, float h, const std::wstring& title) {
    FillRound(g, RectF(x, y, w, h), 14, Hex(TH().panel, 210));
    StrokeRound(g, RectF(x, y, w, h), 14, Hex(TH().border, 135), 1.1f);
    if (!title.empty()) {
        SolidBrush b(Hex(TH().accent));
        FillRectF(g, &b, x + 14, y + 15, 3.5f, 15);
        DrawStr(g, title, GetFont(13.5f, true), RectF(x + 24, y + 8, w - 40, 26), Hex(TH().text), 0, 1);
    }
}

static void DrawBadge(Graphics& g, float x, float y, const std::wstring& s, int col) {
    Font* f = GetFont(10.5f, true);
    RectF bounds(0, 0, 500, 30);
    StringFormat sf; sf.SetFormatFlags(StringFormatFlagsNoClip);
    RectF m(0,0,0,0); g.MeasureString(s.c_str(), (INT)s.size(), f, bounds, &sf, &m);
    float w = m.Width + 18, h = 21;
    FillRound(g, RectF(x, y, w, h), 10, Hex(col, 48));
    StrokeRound(g, RectF(x, y, w, h), 10, Hex(col, 175), 1.0f);
    DrawStr(g, s, f, RectF(x, y, w, h + 1), Hex(col), 1, 1);
}

// ---------------------------------------------------------- 连接球
static void DrawConnectOrb(Graphics& g, float cx, float cy, float rad, bool hover) {
    int a1 = g_connected ? TH().ok : (g_connecting ? TH().warn : TH().accent);
    int a2 = g_connected ? TH().accent2 : (g_connecting ? TH().warn : TH().accent2);

    float pulse = 1.0f + 0.045f * sinf(g_ring * 0.9f);
    for (int i = 3; i >= 1; --i) {
        float rr = (rad + 14.0f + i * 9.0f) * pulse;
        Pen pen(Hex(a1, g_connected ? 40 : 22), 1.0f);
        g.DrawEllipse(&pen, cx - rr, cy - rr, rr * 2, rr * 2);
    }
    for (int i = 0; i < 44; ++i) {
        float ang = (float)i / 44.0f * 6.2832f + g_ring * 0.22f;
        float rr = (rad + 34.0f) + (i % 4) * 5.0f;
        float px = cx + cosf(ang) * rr, py = cy + sinf(ang) * rr;
        SolidBrush dot(Hex(a1, (i % 3 == 0) ? 200 : 95));
        float ds = (i % 5 == 0) ? 3.4f : 2.2f;
        FillEllF(g, &dot, px - ds / 2, py - ds / 2, ds, ds);
    }

    float tr = rad + 12.0f;
    Pen track(Hex(TH().border, 195), 9.0f);
    g.DrawEllipse(&track, cx - tr, cy - tr, tr * 2, tr * 2);

    if (g_connecting) {
        Pen gp(Hex(TH().warn), 9.0f); gp.SetStartCap(LineCapRound); gp.SetEndCap(LineCapRound);
        g.DrawArc(&gp, cx - tr, cy - tr, tr * 2, tr * 2, -90, 360.0f * g_connectProgress);
    } else if (g_connected) {
        Pen gp(Hex(a1), 9.0f); gp.SetStartCap(LineCapRound); gp.SetEndCap(LineCapRound);
        g.DrawArc(&gp, cx - tr, cy - tr, tr * 2, tr * 2, 0, 360);
        Pen gp2(Hex(a2, 150), 5.0f); gp2.SetStartCap(LineCapRound); gp2.SetEndCap(LineCapRound);
        g.DrawArc(&gp2, cx - tr, cy - tr, tr * 2, tr * 2, -90 + fmodf(g_ring * 26.0f, 360.0f), 110);
    } else {
        Pen gp(Hex(a1, hover ? 255 : 175), 9.0f); gp.SetStartCap(LineCapRound); gp.SetEndCap(LineCapRound);
        g.DrawArc(&gp, cx - tr, cy - tr, tr * 2, tr * 2, -90 + fmodf(g_ring * 42.0f, 360.0f), 70);
    }

    GraphicsPath orb; orb.AddEllipse(cx - rad, cy - rad, rad * 2, rad * 2);
    PathGradientBrush pgb(&orb);
    pgb.SetCenterColor(Hex(a1));
    Color bc[1] = { Hex(a2) };
    INT bcCnt = 1; pgb.SetSurroundColors(bc, &bcCnt);
    pgb.SetCenterPoint(PointF(cx - rad * 0.3f, cy - rad * 0.35f));
    g.FillPath(&pgb, &orb);

    Region prev;
    g.GetClip(&prev);
    g.SetClip(&orb, CombineModeReplace);
    SolidBrush sheen(Hex(0xFFFFFF, 40));
    FillEllF(g, &sheen, cx - rad, cy - rad - rad * 0.5f, rad * 2, rad * 0.95f);
    g.ResetClip();
    g.SetClip(&prev, CombineModeReplace);

    Pen icon(Hex(0xFFFFFF, 245), 5.0f);
    icon.SetStartCap(LineCapRound); icon.SetEndCap(LineCapRound);
    float ir = rad * 0.34f;
    g.DrawArc(&icon, cx - ir, cy - ir + 6, ir * 2, ir * 2, 55, 250);
    DrawLineF(g, &icon, cx, cy - ir - 9, cx, cy + 2);

    std::wstring s = g_connected ? L"已连接（伪装）"
                     : (g_connecting ? Fmt(L"连接中 %d%%", (int)(g_connectProgress * 100))
                                     : (hover ? L"点击连接" : L"点击开始"));
    DrawStr(g, s, GetFont(13.0f, true), RectF(cx - rad - 70, cy + rad * 0.60f, rad * 2 + 140, 24), Hex(0xFFFFFF), 1, 1);

    AddHit(cx - rad - 14, cy - rad - 14, (rad + 14) * 2, (rad + 14) * 2, ID_CONNECT);
}

// ---------------------------------------------------------- 速率曲线
static void DrawChart(Graphics& g, float x, float y, float w, float h) {
    Pen gp(Hex(TH().border, 125), 1.0f);
    for (int i = 0; i <= 4; ++i) {
        float yy = y + h * (float)i / 4.0f;
        DrawLineF(g, &gp, x, yy, x + w, yy);
    }
    if (g_hist.size() < 3) return;

    float maxv = 12.0f;
    for (size_t i = 0; i < g_hist.size(); ++i) if (g_hist[i] > maxv) maxv = g_hist[i];
    maxv *= 1.15f;

    std::vector<PointF> pts;
    int n = (int)g_hist.size();
    for (int i = 0; i < n; ++i) {
        float px = x + w * (float)i / (float)(n - 1);
        float py = y + h - (h * (g_hist[i] / maxv));
        pts.push_back(PointF(px, py));
    }
    GraphicsPath area;
    area.AddLine(pts[0].X, y + h, pts[0].X, pts[0].Y);
    for (int i = 1; i < n; ++i) area.AddLine(pts[i - 1], pts[i]);
    area.AddLine(pts[n - 1].X, pts[n - 1].Y, pts[n - 1].X, y + h);
    area.CloseFigure();
    LinearGradientBrush lgb(RectF(x, y, w, h), Hex(TH().accent2, 130), Hex(TH().accent, 12), LinearGradientModeVertical);
    g.FillPath(&lgb, &area);

    Pen lp(Hex(TH().accent2), 2.2f); lp.SetLineJoin(LineJoinRound);
    g.DrawCurve(&lp, &pts[0], n, 0.35f);
    SolidBrush hb(Hex(TH().accent2));
    FillEllF(g, &hb, pts[n - 1].X - 3.5f, pts[n - 1].Y - 3.5f, 7, 7);
    DrawStr(g, Fmt(L"%.0f Mbps", maxv), GetMono(9.5f), RectF(x, y - 15, 80, 13), Hex(TH().sub), 0, 0);
}

// ---------------------------------------------------------- 顶栏 / 底栏
static void DrawTopBar(Graphics& g, float mx, float my) {
    LinearGradientBrush lb(RectF(0, 0, (REAL)WIN_W, TOPBAR), Hex(TH().panelHi, 238), Hex(TH().panel, 155), LinearGradientModeVertical);
    FillRectF(g, &lb, 0, 0, WIN_W, TOPBAR);
    SolidBrush ln(Hex(TH().accent, 75));
    FillRectF(g, &ln, 0, TOPBAR - 1.2f, WIN_W, 1.2f);

    float lx = 18, ly = 15, ld = 28;
    GraphicsPath lg; lg.AddEllipse(lx, ly, ld, ld);
    PathGradientBrush pgb(&lg);
    pgb.SetCenterColor(Hex(TH().accent2));
    Color bc[1] = { Hex(TH().accent) };
    INT bcCnt = 1; pgb.SetSurroundColors(bc, &bcCnt);
    g.FillPath(&pgb, &lg);
    Pen wp(Hex(0xFFFFFF, 238), 2.0f); wp.SetStartCap(LineCapRound); wp.SetEndCap(LineCapRound);
    g.DrawArc(&wp, lx + 8.0f, ly + 9.0f, 12.0f, 12.0f, 40.0f, 260.0f);
    DrawLineF(g, &wp, lx + 14, ly + 6.5f, lx + 14, ly + 14);

    DrawStr(g, L"幻连 VPN", GetFont(16.5f, true), RectF(54, 9, 130, 23), Hex(TH().text), 0, 1);
    DrawStr(g, L"PhantomLink · DEMO", GetFont(9.5f, false), RectF(54, 31, 170, 15), Hex(TH().sub), 0, 1);

    float tx = 202, tw = 74, th = 32, ty = (TOPBAR - th) / 2;
    for (int i = 0; i < kTabCount; ++i) {
        RectF r(tx + i * (tw + 5), ty, tw, th);
        bool on = (g_tab == i);
        bool hv = !on && (mx >= r.X && mx < r.GetRight() && my >= r.Y && my < r.GetBottom());
        if (on) {
            FillGrad(g, r, 16, TH().accent, TH().accent2, false);
            DrawStr(g, kTabNames[i], GetFont(13.0f, true), r, Hex(0xFFFFFF), 1, 1);
        } else {
            if (hv) FillRound(g, r, 16, Hex(TH().panelHi, 195));
            DrawStr(g, kTabNames[i], GetFont(13.0f, false), r, Hex(TH().sub), 1, 1);
        }
        AddHit(r.X, r.Y, r.Width, r.Height, ID_TAB0 + i);
    }

    std::wstring st = g_connected ? L"隧道在线（假）" : (g_connecting ? L"握手中…" : L"未连接");
    int stc = g_connected ? TH().ok : (g_connecting ? TH().warn : TH().sub);
    if (!g_connected && !g_connecting && g_statusTicks > 0) { st = g_statusText; stc = g_statusColor; }
    float pillW = 126, pillH = 26, pillX = WIN_W - 104 - pillW - 16, pillY = (TOPBAR - pillH) / 2;
    FillRound(g, RectF(pillX, pillY, pillW, pillH), 13, Hex(stc, 42));
    StrokeRound(g, RectF(pillX, pillY, pillW, pillH), 13, Hex(stc, 155), 1.0f);
    float bd = 8 + 2.5f * (0.5f + 0.5f * sinf(g_ring * 3.0f));
    SolidBrush bb(Hex(stc));
    FillEllF(g, &bb, pillX + 13 + (10 - bd) / 2, pillY + (pillH - bd) / 2, bd, bd);
    DrawStr(g, st, GetFont(11.5f, true), RectF(pillX + 30, pillY, pillW - 32, pillH + 1), Hex(stc), 0, 1);

    const wchar_t* wt[2] = { L"—", L"✕" };
    for (int i = 0; i < 2; ++i) {
        float bx = WIN_W - 104 + i * 50, by = 12, bw = 44, bh = 34;
        bool hv = (mx >= bx && mx < bx + bw && my >= by && my < by + bh);
        if (hv) FillRound(g, RectF(bx, by, bw, bh), 9, Hex(i ? 0xE04B4B : TH().panelHi, i ? 215 : 205));
        DrawStr(g, wt[i], GetFont(13.0f, true), RectF(bx, by + 1, bw, bh),
                (hv && i) ? Hex(0xFFFFFF) : Hex(TH().sub), 1, 1);
        AddHit(bx, by, bw, bh, i ? ID_CLOSE : ID_MIN);
    }
}

static void DrawBottomBar(Graphics& g) {
    float y = (float)WIN_H - BOTBAR;
    LinearGradientBrush lb(RectF(0, y, (REAL)WIN_W, BOTBAR), Hex(TH().panel, 155), Hex(TH().panelHi, 230), LinearGradientModeVertical);
    FillRectF(g, &lb, 0, y, WIN_W, BOTBAR);
    SolidBrush ln(Hex(TH().accent, 65));
    FillRectF(g, &ln, 0, y, WIN_W, 1.2f);

    DrawBadge(g, 18, y + 18, L"演示程序 · 无任何真实网络功能", TH().warn);

    struct Cell { float x; const wchar_t* k; };
    Cell cells[6] = { {226, L"虚拟 IP"}, {340, L"下行"}, {448, L"上行"}, {556, L"流量"}, {672, L"在线时长"}, {790, L"节点延迟"} };
    for (int i = 0; i < 6; ++i) {
        std::wstring v;
        int col = TH().text;
        switch (i) {
            case 0: v = g_vip; break;
            case 1: v = Fmt(L"%.2f Mbps", g_down); col = TH().accent2; break;
            case 2: v = Fmt(L"%.2f Mbps", g_up);   col = TH().accent; break;
            case 3: v = BytesToStr(g_bytesDown + g_bytesUp); break;
            case 4: v = SecToStr(g_uptime); break;
            default: v = g_connected ? PingText(CurSrv().ping) : L"—";
                     col = g_connected ? TH().ok : TH().sub; break;
        }
        DrawStr(g, cells[i].k, GetFont(9.5f, false), RectF(cells[i].x, y + 10, 116, 14), Hex(TH().sub), 0, 1);
        DrawStr(g, v, GetFont(12.0f, true), RectF(cells[i].x, y + 23, 120, 19), Hex(col), 0, 1);
    }
}

// ---------------------------------------------------------- 标签页：主页
static void TabHome(Graphics& g, float x, float y, float w, float h, float mx, float my) {
    float lw = w * 0.46f;
    DrawPanel(g, x, y, lw, h, L"");
    float cx = x + lw / 2, cy = y + 178, rad = 78;
    DrawConnectOrb(g, cx, cy, rad, IsHover(ID_CONNECT, mx, my));

    std::wstring stBig = g_connected ? L"加密隧道已建立（界面模拟）"
                        : (g_connecting ? L"正在协商参数，请稍候…" : L"当前为直连状态");
    int stBigCol = TH().text;
    if (!g_connected && !g_connecting && g_statusTicks > 0) { stBig = g_statusText; stBigCol = g_statusColor; }
    DrawStr(g, stBig, GetFont(15.0f, true), RectF(x + 16, cy + 118, lw - 32, 26), Hex(stBigCol), 1, 1);
    DrawStr(g, Fmt(L"节点：%s", CurSrv().name), GetFont(11.5f, false),
            RectF(x + 16, cy + 148, lw - 32, 20), Hex(TH().sub), 1, 1);
    DrawStr(g, Fmt(L"协议 %s · 出口 %s · IP %s", kProtocols[g_proto], CurSrv().region, g_vip.c_str()),
            GetFont(10.5f, false), RectF(x + 16, cy + 170, lw - 32, 18), Hex(TH().sub), 1, 1);

    float iy = y + h - 96;
    const wchar_t* keys[3] = { L"延迟", L"抖动", L"丢包" };
    for (int i = 0; i < 3; ++i) {
        float iw = (lw - 44) / 3;
        float ix = x + 18 + i * ((lw - 36) / 3);
        FillRound(g, RectF(ix, iy, iw, 66), 11, Hex(TH().panelHi, 195));
        StrokeRound(g, RectF(ix, iy, iw, 66), 11, Hex(TH().border, 115), 1.0f);
        std::wstring v = !g_connected ? L"—"
            : (i == 0 ? PingText(imax(1, CurSrv().ping + RndI(-5, 10)))
              : (i == 1 ? Fmt(L"%.1f ms", RndF(0.4f, 6.0f)) : Fmt(L"%.1f%%", RndF(0.0f, 0.9f))));
        DrawStr(g, keys[i], GetFont(10.5f, false), RectF(ix, iy + 11, iw, 16), Hex(TH().sub), 1, 1);
        DrawStr(g, v, GetFont(15.0f, true), RectF(ix, iy + 28, iw, 26),
                Hex(i == 0 ? TH().accent2 : (i == 1 ? TH().text : TH().ok)), 1, 1);
    }

    float rx = x + lw + 14, rw = w - lw - 14;
    DrawPanel(g, rx, y, rw, h * 0.50f, L"实时速率（随机生成）");
    DrawStr(g, Fmt(L"↓ %.2f Mbps", g_down), GetFont(21.0f, true), RectF(rx + 20, y + 42, rw * 0.5f, 32), Hex(TH().accent2), 0, 0);
    DrawStr(g, Fmt(L"↑ %.2f Mbps", g_up), GetFont(21.0f, true), RectF(rx + rw * 0.5f, y + 42, rw * 0.5f - 24, 32), Hex(TH().accent), 2, 0);
    DrawChart(g, rx + 20, y + 88, rw - 40, h * 0.50f - 88 - 20);
    if (g_speedTesting) DrawBadge(g, rx + rw - 112, y + 10, Fmt(L"测速 %.0f%%", g_speedTestPhase * 100), TH().warn);

    float by = y + h * 0.50f + 14;
    float bh2 = h - (by - y);
    DrawPanel(g, rx, by, rw, bh2, L"快捷操作");
    float bw = (rw - 26 - 12) / 2, bhh = 40, bx0 = rx + 13, byy = by + 46;
    DrawButton(g, bx0, byy, bw, bhh, (g_connected || g_connecting) ? L"断开隧道" : L"立即连接",
               ID_CONNECT2, g_connected ? 0xE05555 : TH().accent, g_connected ? 0xA83A3A : TH().accent2,
               IsHover(ID_CONNECT2, mx, my), true, 14.0f);
    DrawButton(g, bx0 + bw + 12, byy, bw, bhh, L"重新协商", ID_RECONNECT, TH().panelHi, TH().panelHi,
               IsHover(ID_RECONNECT, mx, my), false, 13.0f, 10, TH().accent);
    DrawButton(g, bx0, byy + bhh + 12, bw, bhh, L"一键测速", ID_SPEEDTEST, TH().accent2, TH().accent,
               IsHover(ID_SPEEDTEST, mx, my), true, 14.0f);
    DrawButton(g, bx0 + bw + 12, byy + bhh + 12, bw, bhh, L"轮换节点", ID_ROTATE, TH().panelHi, TH().panelHi,
               IsHover(ID_ROTATE, mx, my), false, 13.0f, 10, TH().accent2);
    DrawButton(g, bx0, byy + (bhh + 12) * 2, bw * 2 + 12, bhh,
               g_connected ? L"重新分配虚拟 IP" : L"重新分配虚拟 IP（需先连接）", ID_NEWIP,
               TH().panelHi, TH().panelHi, g_connected && IsHover(ID_NEWIP, mx, my), false, 13.0f, 10,
               g_connected ? TH().text : TH().sub);
    DrawStr(g, L"提示：以上数字全部由本地随机数产生，本程序不会连接任何服务器。",
            GetFont(10.5f, false), RectF(bx0, byy + (bhh + 12) * 2 + bhh + 7, rw - 26, 20), Hex(TH().warn), 0, 1);
}

// ---------------------------------------------------------- 标签页：节点
static void TabServers(Graphics& g, float x, float y, float w, float h, float mx, float my) {
    DrawPanel(g, x, y, w, h, L"节点列表（虚构数据）");
    float rowH = 52, listY = y + 46;
    int vis = (int)((h - 46 - 66) / rowH);
    if (g_srvTop > kServerCount - vis) g_srvTop = imax(0, kServerCount - vis);
    if (g_srvTop < 0) g_srvTop = 0;

    for (int i = g_srvTop; i < kServerCount; ++i) {
        int slot = i - g_srvTop;
        if (slot >= vis) break;
        float ry = listY + slot * rowH + 4;
        RectF r(x + 14, ry, w - 28, rowH - 8);
        bool sel = (i == g_selServer);
        bool hv = !sel && (mx >= r.X && mx < r.GetRight() && my >= r.Y && my < r.GetBottom());
        if (sel) FillGrad(g, r, 12, TH().accent, TH().accent2, false);
        else {
            FillRound(g, r, 12, Hex(TH().panelHi, hv ? 238 : 178));
            StrokeRound(g, r, 12, Hex(TH().border, hv ? 205 : 115), 1.0f);
        }
        GraphicsPath fp; RoundPath(fp, r.X + 12, r.Y + 13, 30, 20, 5);
        SolidBrush fb(Hex(kServers[i].color)); g.FillPath(&fb, &fp);
        SolidBrush fb2(Hex(0xFFFFFF, 60)); FillRectF(g, &fb2, r.X + 12, r.Y + 23, 30, 10);
        DrawStr(g, kServers[i].region, GetFont(8.5f, true), RectF(r.X + 12, r.Y + 12, 30, 21),
                Hex(sel ? 0x0E1C2C : 0xFFFFFF), 1, 1);

        DrawStr(g, kServers[i].name, GetFont(13.0f, sel), RectF(r.X + 54, r.Y + 8, w * 0.40f, 21),
                Hex(sel ? 0xFFFFFF : TH().text), 0, 0);
        float lbx = r.X + 54, lby = r.Y + 32, lbw = 150;
        FillRound(g, RectF(lbx, lby, lbw, 6), 3, Hex(0x000000, sel ? 60 : 115));
        int lc = kServers[i].load < 50 ? TH().ok : (kServers[i].load < 75 ? TH().warn : 0xFF5C5C);
        if (sel) lc = 0x0E1C2C;
        FillRound(g, RectF(lbx, lby, lbw * kServers[i].load / 100.0f, 6), 3, Hex(lc));
        DrawStr(g, Fmt(L"负载 %d%%", kServers[i].load), GetFont(9.5f, false),
                RectF(lbx + lbw + 10, lby - 4, 100, 15), Hex(sel ? 0xFFFFFF : TH().sub), 0, 1);
        float pingR = sel ? (r.GetRight() - 100) : (r.GetRight() - 14);
        DrawStr(g, Fmt(L"%d ms", kServers[i].ping), GetFont(14.0f, true),
                RectF(pingR - 82, r.Y, 82, r.Height), Hex(sel ? 0xFFFFFF : lc), 2, 1);
        if (sel) DrawBadge(g, r.GetRight() - 82, r.Y + 8, L"当前", TH().ok);
        AddHit(r.X, r.Y, r.Width, r.Height, ID_SRV_BASE + i);
    }

    float by = y + h - 58;
    DrawButton(g, x + 14, by, 42, 38, L"↑", ID_SRV_UP, TH().panelHi, TH().panelHi, IsHover(ID_SRV_UP, mx, my), false, 13.0f, 9, TH().sub);
    DrawButton(g, x + 62, by, 42, 38, L"↓", ID_SRV_DOWN, TH().panelHi, TH().panelHi, IsHover(ID_SRV_DOWN, mx, my), false, 13.0f, 9, TH().sub);
    DrawButton(g, x + 112, by, 140, 38, L"随机推荐节点", ID_SRV_FAV, TH().panelHi, TH().panelHi, IsHover(ID_SRV_FAV, mx, my), false, 12.5f, 9, TH().accent2);
    DrawButton(g, x + w - 196, by, 182, 38, Fmt(L"连接「%s」", CurSrv().name), ID_SRV_CONNECT,
               TH().accent, TH().accent2, IsHover(ID_SRV_CONNECT, mx, my), true, 12.5f);
    DrawStr(g, Fmt(L"共 %d 个虚构节点 · 显示第 %d–%d 个 · 滚轮可滚动", kServerCount, g_srvTop + 1,
                   imin(kServerCount, g_srvTop + vis)),
            GetFont(10.5f, false), RectF(x + 264, by + 4, w - 480, 30), Hex(TH().sub), 0, 1);
}

// ---------------------------------------------------------- 标签页：协议
static void TabProtocol(Graphics& g, float x, float y, float w, float h, float mx, float my) {
    DrawPanel(g, x, y, w, h * 0.40f, L"隧道协议（仅界面选项，不会真的生效）");
    float cw = (w - 28 - 3 * 12) / 4, chh = 62;
    for (int i = 0; i < kProtoCount; ++i) {
        float px = x + 14 + (i % 4) * (cw + 12);
        float py = y + 48 + (i / 4) * (chh + 12);
        RectF r(px, py, cw, chh);
        bool sel = (g_proto == i);
        bool hv = !sel && (mx >= r.X && mx < r.GetRight() && my >= r.Y && my < r.GetBottom());
        if (sel) FillGrad(g, r, 12, TH().accent, TH().accent2, false);
        else {
            FillRound(g, r, 12, Hex(TH().panelHi, hv ? 238 : 178));
            StrokeRound(g, r, 12, Hex(TH().border, hv ? 205 : 115), 1.0f);
        }
        DrawStr(g, kProtocols[i], GetFont(13.0f, sel), RectF(px + 12, py + 11, cw - 24, 22),
                Hex(sel ? 0xFFFFFF : TH().text), 0, 0);
        DrawStr(g, sel ? L"已选中（界面而已）" : L"点击选择", GetFont(9.5f, false),
                RectF(px + 12, py + 35, cw - 24, 18), Hex(sel ? 0xFFFFFF : TH().sub), 0, 0);
        AddHit(px, py, cw, chh, ID_PROTO_BASE + i);
    }

    float ry = y + h * 0.40f + 12;
    DrawPanel(g, x, ry, w, h - (ry - y), L"链路参数");
    float lx = x + 20, lw = w - 40, iy = ry + 54;

    DrawStr(g, L"服务端口", GetFont(12.0f, false), RectF(lx, iy, 104, 24), Hex(TH().sub), 0, 1);
    RectF portBox(lx + 112, iy, 150, 34);
    FillRound(g, portBox, 9, Hex(g_portEdit ? TH().accent : TH().panelHi, g_portEdit ? 46 : 235));
    StrokeRound(g, portBox, 9, Hex(g_portEdit ? TH().accent : TH().border, g_portEdit ? 245 : 165),
                g_portEdit ? 1.7f : 1.0f);
    if (g_portEdit) {
        // 输入态：直接显示键盘敲入的数字，末尾画闪烁光标
        bool caretOn = ((g_tick / 16) % 2) == 0;
        std::wstring shown = g_portBuf + (caretOn ? L"|" : L"");
        DrawStr(g, shown, GetFont(14.0f, true), RectF(portBox.X + 12, iy + 1, portBox.Width - 24, 32),
                Hex(TH().text), 0, 1);
        DrawStr(g, L"输入后回车确认 · Esc 取消", GetFont(9.5f, false),
                RectF(portBox.X, iy + 36, 230, 16), Hex(TH().accent, 215), 0, 0);
    } else {
        DrawStr(g, Fmt(L"%d", g_port), GetFont(14.0f, true),
                RectF(portBox.X, iy + 1, portBox.Width, 32), Hex(TH().text), 1, 1);
    }
    AddHit(portBox.X, portBox.Y, portBox.Width, portBox.Height, ID_PORT_EDIT);
    DrawButton(g, lx + 272, iy, 34, 34, L"−", ID_PORT_DN, TH().panelHi, TH().panelHi, IsHover(ID_PORT_DN, mx, my), false, 15.0f, 9, TH().accent);
    DrawButton(g, lx + 312, iy, 34, 34, L"＋", ID_PORT_UP, TH().panelHi, TH().panelHi, IsHover(ID_PORT_UP, mx, my), false, 15.0f, 9, TH().accent);

    DrawStr(g, L"MTU", GetFont(12.0f, false), RectF(lx, iy + 58, 104, 24), Hex(TH().sub), 0, 1);
    float sx = lx + 112, sw = lw - 280, sy = iy + 68;
    FillRound(g, RectF(sx, sy, sw, 8), 4, Hex(TH().panelHi, 235));
    float frac = (float)(g_mtu - 576) / (float)(1500 - 576);
    FillGrad(g, RectF(sx, sy, imax(8, sw * frac), 8), 4, TH().accent, TH().accent2, false);
    float kx = sx + sw * frac;
    SolidBrush kk(Hex(0xFFFFFF)); FillEllF(g, &kk, kx - 10, sy - 6, 20, 20);
    SolidBrush ki(Hex(TH().accent)); FillEllF(g, &ki, kx - 5, sy - 1, 10, 10);
    DrawStr(g, Fmt(L"%d", g_mtu), GetFont(13.5f, true), RectF(sx + sw + 16, sy - 11, 56, 26), Hex(TH().text), 0, 1);
    DrawButton(g, lx + lw - 78, sy - 13, 34, 34, L"−", ID_MTU_DN, TH().panelHi, TH().panelHi, IsHover(ID_MTU_DN, mx, my), false, 13.0f, 8, TH().sub);
    DrawButton(g, lx + lw - 38, sy - 13, 34, 34, L"＋", ID_MTU_UP, TH().panelHi, TH().panelHi, IsHover(ID_MTU_UP, mx, my), false, 13.0f, 8, TH().sub);
    AddHit(sx - 10, sy - 14, sw + 18, 30, ID_MTU_KNOB);

    DrawStr(g, L"DNS 策略", GetFont(12.0f, false), RectF(lx, iy + 120, 110, 24), Hex(TH().sub), 0, 1);
    for (int i = 0; i < kDnsCount; ++i) {
        float cxp = lx + 112 + i * 118;
        DrawChip(g, cxp, iy + 114, 108, 36, kDnsList[i], ID_DNS_BASE + i, g_dns == i, 0, IsHover(ID_DNS_BASE + i, mx, my));
    }
    DrawStr(g, L"混淆方式", GetFont(12.0f, false), RectF(lx, iy + 174, 110, 24), Hex(TH().sub), 0, 1);
    for (int i = 0; i < kObfCount; ++i)
        DrawChip(g, lx + 112 + i * 118, iy + 168, 108, 36, kObfList[i], ID_OBF_BASE + i,
                 g_obf == i, TH().accent2, IsHover(ID_OBF_BASE + i, mx, my));
    DrawStr(g, L"以上参数改动只影响界面显示，不写入任何配置、不改变任何网络行为。",
            GetFont(10.5f, false), RectF(lx, iy + 212, lw, 20), Hex(TH().warn), 0, 1);
}

// ---------------------------------------------------------- 标签页：设置
static void TabSettings(Graphics& g, float x, float y, float w, float h, float mx, float my) {
    float colW = (w - 14) / 2;
    DrawPanel(g, x, y, colW, h, L"功能开关（点了也只是变个颜色）");
    for (int i = 0; i < kToggleCount; ++i) {
        float iy = y + 52 + i * 42;
        if (iy + 30 > y + h - 12) break;
        FillRound(g, RectF(x + 14, iy - 7, colW - 28, 36), 9,
                  g_toggles[i] ? Hex(TH().accent, 30) : Hex(TH().panelHi, 135));
        DrawStr(g, kToggleNames[i], GetFont(12.5f, false), RectF(x + 26, iy - 6, colW - 130, 34),
                Hex(g_toggles[i] ? TH().text : TH().sub), 0, 1);
        DrawStr(g, g_toggles[i] ? L"已开" : L"已关", GetFont(10.5f, false),
                RectF(x + colW - 130, iy - 6, 46, 34), Hex(g_toggles[i] ? TH().ok : TH().sub), 2, 1);
        DrawToggle(g, x + colW - 76, iy + 0, g_toggles[i], ID_TGL_BASE + i, IsHover(ID_TGL_BASE + i, mx, my));
    }

    float rx = x + colW + 14;
    DrawPanel(g, rx, y, colW, h * 0.50f, L"配色主题");
    float cellW = (colW - 32 - 18) / 4;
    for (int i = 0; i < kThemeCount; ++i) {
        float gx = rx + 16 + (i % 4) * (cellW + 6);
        float gy = y + 50 + (i / 4) * 62;
        RectF r(gx, gy, cellW, 56);
        bool sel = (!g_usingCustom && g_themeIdx == i);
        bool hv = !sel && (mx >= r.X && mx < r.GetRight() && my >= r.Y && my < r.GetBottom());
        FillRound(g, r, 9, Hex(TH().panelHi, hv ? 235 : 150));
        if (sel) StrokeRound(g, r, 9, Hex(TH().accent, 240), 1.7f); else StrokeRound(g, r, 9, Hex(TH().border, 160), 1.0f);
        GraphicsPath sp; RoundPath(sp, r.X + 8, r.Y + 8, r.Width - 16, 22, 6);
        LinearGradientBrush lb(RectF(r.X + 8, r.Y + 8, r.Width - 16, 22),
                               Hex(kThemes[i].accent), Hex(kThemes[i].accent2), LinearGradientModeHorizontal);
        g.FillPath(&lb, &sp);
        DrawStr(g, kThemes[i].name, GetFont(10.5f, sel), RectF(r.X + 6, r.Y + 32, r.Width - 12, 22),
                Hex(sel ? TH().accent : TH().text), 1, 1);
        AddHit(r.X, r.Y, r.Width, r.Height, ID_THEME_BASE + i);
    }

    float cy = y + 50 + 124;
    RectF cb(rx + 16, cy, colW - 32, 42);
    FillRound(g, cb, 10, Hex(g_usingCustom ? TH().accent : TH().panelHi, g_usingCustom ? 52 : 150));
    if (g_usingCustom) StrokeRound(g, cb, 10, Hex(TH().accent, 240), 1.7f); else StrokeRound(g, cb, 10, Hex(TH().border, 160), 1.0f);
    GraphicsPath csp; RoundPath(csp, cb.X + 9, cb.Y + 11, 20, 20, 6);
    LinearGradientBrush clb(RectF(cb.X + 9, cb.Y + 11, 20, 20), Hex(g_customBase),
                            Hex(Blend(g_customBase, 0xFFFFFF, 0.35)), LinearGradientModeHorizontal);
    g.FillPath(&clb, &csp);
    DrawStr(g, g_usingCustom ? L"自定义配色 · 使用中" : L"自定义配色", GetFont(11.5f, g_usingCustom),
            RectF(cb.X + 36, cb.Y, colW - 220, cb.Height + 1), Hex(g_usingCustom ? TH().accent : TH().text), 0, 1);
    AddHit(cb.X, cb.Y, cb.Width, cb.Height, ID_CUSTOMSEL);
    DrawButton(g, cb.GetRight() - 150, cb.Y + 6, 82, 30, L"选色…", ID_PICKCOLOR, TH().panelHi, TH().panelHi,
               IsHover(ID_PICKCOLOR, mx, my), false, 11.5f, 8, TH().accent);
    DrawButton(g, cb.GetRight() - 62, cb.Y + 6, 54, 30, L"重置", ID_RESETCOLOR, TH().panelHi, TH().panelHi,
               IsHover(ID_RESETCOLOR, mx, my), false, 11.5f, 8, TH().sub);

    float ay = y + h * 0.50f + 12;
    float ah = h - (ay - y);
    DrawPanel(g, rx, ay, colW, ah, L"关于本程序");
    const wchar_t* about[6] = {
        L"幻连 VPN（PhantomLink）演示版 v9.4.2",
        L"C++ / Win32 / GDI+ 手写界面，无第三方库",
        L"重要说明：",
        L"  · 程序里没有网络代码，不会建立任何隧道；",
        L"  · 节点、延迟、速率、IP 全部是随机显示的假数据；",
        L"  · 仅供界面效果演示，不具备任何代理或加速能力。",
    };
    for (int i = 0; i < 6; ++i)
        DrawStr(g, about[i], GetFont(i == 0 ? 13.0f : 11.5f, (i == 0 || i == 2)),
                RectF(rx + 20, ay + 40 + i * 23, colW - 40, 23),
                Hex(i == 2 ? TH().warn : (i == 0 ? TH().text : TH().sub)), 0, 1);
    DrawButton(g, rx + 20, ay + ah - 46, 152, 36, L"复制说明文本", ID_COPYIP, TH().panelHi, TH().panelHi,
               IsHover(ID_COPYIP, mx, my), false, 12.5f, 9, TH().accent);
}

// ---------------------------------------------------------- 标签页：日志
static void TabLogs(Graphics& g, float x, float y, float w, float h, float mx, float my) {
    DrawPanel(g, x, y, w, h, L"运行日志（全部为本地生成的文字）");
    float rowH = 22;
    int vis = (int)((h - 46 - 60) / rowH);
    if (g_logTop > (int)g_logs.size() - vis) g_logTop = imax(0, (int)g_logs.size() - vis);
    if (g_logTop < 0) g_logTop = 0;

    Region old; g.GetClip(&old);
    Region clip(RectF(x + 12, y + 42, w - 24, vis * rowH + 8));
    g.SetClip(&clip);
    for (int i = 0; i < vis && g_logTop + i < (int)g_logs.size(); ++i) {
        const std::wstring& line = g_logs[g_logTop + i];
        float ly = y + 46 + i * rowH;
        if (i % 2 == 0) { SolidBrush z(Hex(TH().panelHi, 115)); FillRectF(g, &z, x + 12, ly, w - 24, rowH - 2); }
        int col = TH().sub;
        if (line.find(L"错误") != std::wstring::npos) col = 0xFF6B6B;
        else if (line.find(L"已建立") != std::wstring::npos || line.find(L"结束") != std::wstring::npos) col = TH().ok;
        else if (line.find(L"取消") != std::wstring::npos || line.find(L"提醒") != std::wstring::npos) col = TH().warn;
        DrawStr(g, line, GetMono(10.5f), RectF(x + 22, ly, w - 44, rowH), Hex(col), 0, 1);
    }
    g.ResetClip();
    g.SetClip(&old, CombineModeReplace);

    float by = y + h - 56;
    DrawButton(g, x + 14, by, 42, 36, L"↑", ID_LOGUP, TH().panelHi, TH().panelHi, IsHover(ID_LOGUP, mx, my), false, 13.0f, 9, TH().sub);
    DrawButton(g, x + 62, by, 42, 36, L"↓", ID_LOGDOWN, TH().panelHi, TH().panelHi, IsHover(ID_LOGDOWN, mx, my), false, 13.0f, 9, TH().sub);
    DrawButton(g, x + 112, by, 150, 36, L"复制全部", ID_LOGCOPY, TH().panelHi, TH().panelHi, IsHover(ID_LOGCOPY, mx, my), false, 12.5f, 9, TH().accent2);
    DrawButton(g, x + w - 132, by, 118, 36, L"清空日志", ID_CLEARLOG, 0xC74E4E, 0x9A3A3A, IsHover(ID_CLEARLOG, mx, my), true, 12.5f);
    DrawStr(g, Fmt(L"%d 条记录 · 只存在于内存，退出即消失", (int)g_logs.size()), GetFont(10.5f, false),
            RectF(x + 284, by + 4, w - 440, 28), Hex(TH().sub), 0, 1);
}

// ---------------------------------------------------------- 绘制主流程
static void OnPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(g_hwnd, &ps);

    Bitmap bmp(WIN_W, WIN_H, PixelFormat32bppPARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);

    POINT pt; GetCursorPos(&pt); ScreenToClient(g_hwnd, &pt);
    float mx = (float)pt.x, my = (float)pt.y;

    LinearGradientBrush bg(RectF(0, 0, (REAL)WIN_W, (REAL)WIN_H), Hex(TH().bgTop), Hex(TH().bgBot), LinearGradientModeBackwardDiagonal);
    FillRectF(g, &bg, 0, 0, WIN_W, WIN_H);

    for (int i = 0; i < 4; ++i) {
        float bx = (i % 2) ? (float)WIN_W - 140.0f : 120.0f;
        float by = (i < 2) ? 130.0f + i * 30.0f : 430.0f - (i - 2) * 40.0f;
        float br = 190.0f + 30.0f * sinf(g_ring * 0.5f + (float)i);
        int cc = (i % 2) ? TH().accent : TH().accent2;
        GraphicsPath gp2; gp2.AddEllipse(bx - br, by - br, br * 2, br * 2);
        PathGradientBrush pgb(&gp2);
        pgb.SetCenterColor(Hex(cc, 46));
        Color bc[1] = { Hex(cc, 0) };
        INT bcCnt = 1; pgb.SetSurroundColors(bc, &bcCnt);
        g.FillPath(&pgb, &gp2);
    }
    for (int yy = 0; yy < 12; ++yy) {
        for (int xx = 0; xx < 24; ++xx) {
            float px = 30.0f + xx * 38.0f, py = 92.0f + yy * 44.0f;
            int al = 16 + 14 * ((xx * 7 + yy * 13) % 4) + (g_connected ? 12 : 0);
            SolidBrush d(Hex(TH().accent, imin(60, al)));
            FillRectF(g, &d, px, py, 2.4f, 2.4f);
        }
    }

    g_hits.clear();
    DrawTopBar(g, mx, my);
    DrawBottomBar(g);

    float cx0 = 16, cy0 = TOPBAR + 12;
    float cw = (float)WIN_W - 32, ch = (float)WIN_H - TOPBAR - BOTBAR - 24;
    if (g_tab == 0)      TabHome(g, cx0, cy0, cw, ch, mx, my);
    else if (g_tab == 1) TabServers(g, cx0, cy0, cw, ch, mx, my);
    else if (g_tab == 2) TabProtocol(g, cx0, cy0, cw, ch, mx, my);
    else if (g_tab == 3) TabSettings(g, cx0, cy0, cw, ch, mx, my);
    else                 TabLogs(g, cx0, cy0, cw, ch, mx, my);

    StrokeRound(g, RectF(0.6f, 0.6f, (REAL)WIN_W - 1.2f, (REAL)WIN_H - 1.2f), RADIUS, Hex(TH().accent, 125), 1.2f);

    Graphics* wg = Graphics::FromHDC(hdc);
    wg->DrawImage(&bmp, 0, 0);
    delete wg;
    EndPaint(g_hwnd, &ps);
}

// ---------------------------------------------------------- 定时刷新
static void OnTimer() {
    g_tick++;
    g_ring += 0.08f;

    if (g_connecting) {
        int before = (int)(g_connectProgress * 100);
        g_connectProgress += 0.02f;
        int after = (int)(g_connectProgress * 100);
        if (g_negFailAt > 0 && after >= g_negFailAt) {
            // 彩蛋：协商到一半，节点“跑路”了
            g_connecting = false; g_connected = false; g_down = 0; g_up = 0;
            g_negFailAt = 0;
            SetStatusText(L"模拟节点已跑路", 150, 0xFF5C5C);
            Log(Fmt(L"重新协商失败（进度 %d%%）：模拟节点已跑路", after));
            Log(L"运维提着服务器连夜离场，只留你在原地转圈（本条为彩蛋，纯界面）");
        } else if (g_connectProgress >= 1.0f) {
            g_connectProgress = 1.0f;
            g_connecting = false;
            g_connected = true;
            g_bytesDown = 0; g_bytesUp = 0; g_uptime = 0;
            g_vip = MakeFakeIP();
            g_country = CurSrv().region;
            Log(Fmt(L"隧道已建立（伪装）：%s · %s · %s", CurSrv().name, kProtocols[g_proto], g_vip.c_str()));
            if (g_cosmicIdx >= 0) Log(L"提示：该节点位于外太空，延迟受光速限制，投诉无门。");
            Log(L"注意：这里的「已连接」只是界面文字，程序没有发出任何网络请求。");
        } else if (after / 25 > before / 25) {
            Log(Fmt(L"握手进度 %d%% …", imin(99, after)));
        }
    }
    if (g_statusTicks > 0 && --g_statusTicks == 0) g_statusText.clear();

    if (g_connected && !g_speedTesting) {
        if (g_tick % 30 == 0) g_uptime++;
        double tDown = RndF(18.0f, 92.0f), tUp = RndF(3.0f, 26.0f);
        g_down += (tDown - g_down) * 0.25;
        g_up += (tUp - g_up) * 0.25;
    } else if (!g_speedTesting) {
        g_down *= 0.86; g_up *= 0.86;
        if (g_down < 0.02) g_down = 0;
        if (g_up < 0.02) g_up = 0;
    }
    if (g_connected) {
        g_bytesDown += (unsigned long long)(g_down * 4100.0);
        g_bytesUp   += (unsigned long long)(g_up * 4100.0);
        if (g_tick % 180 == 0) Log(Fmt(L"心跳（本地计时）· 累计流量 %s", BytesToStr(g_bytesDown + g_bytesUp).c_str()));
    }

    if (g_speedTesting) {
        g_speedTestPhase += 0.012f;
        g_down += RndF(-16.0f, 22.0f);
        if (g_down < 1.0) g_down = 1.0;
        if (g_down > 240.0) g_down = 240.0;
        g_up = g_down * RndF(0.15f, 0.45f);
        if (g_speedTestPhase >= 1.0f) {
            g_speedTesting = false;
            Log(Fmt(L"测速结束：下行 %.1f Mbps / 上行 %.1f Mbps（随机值，无参考意义）", g_down, g_up));
            if (!g_connected) { g_down = 0; g_up = 0; }
        }
    }

    if (g_tick % 2 == 0) {
        g_hist.push_back((float)g_down);
        while (g_hist.size() > 64) g_hist.erase(g_hist.begin());
    }
    InvalidateRect(g_hwnd, NULL, FALSE);
}

// ---------------------------------------------------------- 交互
static void CopyText(const std::wstring& s) {
    if (!OpenClipboard(g_hwnd)) return;
    size_t bytes = (s.size() + 1) * sizeof(wchar_t);
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (h) {
        CopyMemory(GlobalLock(h), s.c_str(), bytes);
        GlobalUnlock(h);
        EmptyClipboard();
        if (!SetClipboardData(CF_UNICODETEXT, h)) GlobalFree(h);
    }
    CloseClipboard();
}

// 端口键盘输入：把缓冲里的数字落到 g_port，非法值回退
static void CommitPort() {
    if (!g_portEdit) return;
    g_portEdit = false;
    int v = _wtoi(g_portBuf.c_str());
    if (g_portBuf.empty() || v < 1 || v > 65535) {
        Log(Fmt(L"端口「%s」不在 1-65535 范围，已恢复为 %d", g_portBuf.c_str(), g_port));
    } else if (v != g_port) {
        Log(Fmt(L"服务端口改为 %d（只改界面显示，不监听任何端口）", v));
        g_port = v;
    }
    g_portBuf = Fmt(L"%d", g_port);
}
static void CancelPort() {
    if (!g_portEdit) return;
    g_portEdit = false;
    g_portBuf = Fmt(L"%d", g_port);
    Log(L"端口输入已取消");
}

static bool HandleHit(int id) {
    if (id == ID_NONE) return false;
    if (id >= ID_SRV_BASE && id < ID_SRV_BASE + kServerCount) {
        g_selServer = id - ID_SRV_BASE;
        g_cosmicIdx = -1;
        Log(Fmt(L"已选中节点：%s（仅界面状态）", kServers[g_selServer].name));
        return true;
    }
    if (id >= ID_PROTO_BASE && id < ID_PROTO_BASE + kProtoCount) {
        g_proto = id - ID_PROTO_BASE;
        Log(Fmt(L"协议切换为 %s（并不会真的生效）", kProtocols[g_proto]));
        return true;
    }
    if (id >= ID_DNS_BASE && id < ID_DNS_BASE + kDnsCount) {
        g_dns = id - ID_DNS_BASE;
        Log(Fmt(L"DNS 策略：%s（本地显示项）", kDnsList[g_dns]));
        return true;
    }
    if (id >= ID_OBF_BASE && id < ID_OBF_BASE + kObfCount) {
        g_obf = id - ID_OBF_BASE;
        Log(Fmt(L"混淆方式切换为 %s（并不会真的生效）", kObfList[g_obf]));
        return true;
    }
    if (id >= ID_TGL_BASE && id < ID_TGL_BASE + kToggleCount) {
        int i = id - ID_TGL_BASE;
        g_toggles[i] = !g_toggles[i];
        Log(Fmt(L"%s：%s", kToggleNames[i], g_toggles[i] ? L"开" : L"关"));
        return true;
    }
    if (id >= ID_THEME_BASE && id < ID_THEME_BASE + kThemeCount) {
        g_themeIdx = id - ID_THEME_BASE;
        g_usingCustom = false;
        Log(Fmt(L"主题已切换为 %s", kThemes[g_themeIdx].name));
        return true;
    }
    if (id == ID_CUSTOMSEL) {
        if (!g_customThemeValid) { BuildThemeFrom(g_customTheme, L"自定义配色", g_customBase); g_customThemeValid = true; }
        g_usingCustom = !g_usingCustom;
        Log(g_usingCustom ? L"已启用自定义配色（颜色仍由本地推导，无网络参与）"
                          : L"已退回预设主题配色");
        return true;
    }
    if (id == ID_PICKCOLOR) {
        COLORREF init = RGB((g_customBase >> 16) & 0xFF, (g_customBase >> 8) & 0xFF, g_customBase & 0xFF);
        COLORREF picked = init;
        CHOOSECOLORW cc; ZeroMemory(&cc, sizeof(cc));
        cc.lStructSize = sizeof(cc);
        cc.hwndOwner = g_hwnd;
        cc.rgbResult = picked;
        cc.lpCustColors = g_custColors;
        cc.Flags = CC_RGBINIT | CC_ANYCOLOR | CC_FULLOPEN;
        cc.lCustData = 0; cc.lpfnHook = NULL; cc.lpTemplateName = NULL;
        if (ChooseColorW(&cc)) {
            picked = cc.rgbResult;
            g_customBase = ((int)GetRValue(picked) << 16) | ((int)GetGValue(picked) << 8) | (int)GetBValue(picked);
            BuildThemeFrom(g_customTheme, L"自定义配色", g_customBase);
            g_customThemeValid = true;
            g_usingCustom = true;
            Log(Fmt(L"自定义配色基准色已更新为 #%06X（整套颜色本地推导）", g_customBase));
        } else {
            Log(L"未选择颜色，保持原配色");
        }
        return true;
    }
    if (id == ID_RESETCOLOR) {
        g_usingCustom = false;
        g_customThemeValid = false;
        g_customBase = 0x2E9BFF;
        Log(L"自定义配色已重置为默认基准色 #2E9BFF");
        return true;
    }
    if (id >= ID_TAB0 && id < ID_TAB0 + kTabCount) { g_tab = id - ID_TAB0; return true; }

    switch (id) {
        case ID_MIN:   ShowWindow(g_hwnd, SW_MINIMIZE); return true;
        case ID_CLOSE: DestroyWindow(g_hwnd); return true;
        case ID_CONNECT: case ID_CONNECT2: ToggleConnect(); return true;
        case ID_RECONNECT:
            if (g_connected) DoDisconnect();
            if (!g_connecting) {
                // 彩蛋：约 40% 几率协商到一半节点“跑路”
                g_negFailPending = (RndI(1, 100) <= 40);
                StartConnect();
            }
            Log(L"已请求重新协商密钥（模拟）");
            return true;
        case ID_SPEEDTEST:
            if (!g_connected) { Log(L"测速前先建立伪装隧道"); StartConnect(); }
            StartSpeedTest();
            return true;
        case ID_ROTATE: {
            // 彩蛋：约 1/4 几率跳出地球，轮换到月球/火星/其他行星
            if (RndI(1, 100) <= 25) {
                int old = g_cosmicIdx;
                do { g_cosmicIdx = RndI(0, kCosmicCount - 1); } while (g_cosmicIdx == old && kCosmicCount > 1);
                const Server& cs = CurSrv();
                if (g_connected) { g_vip = MakeFakeIP(); g_country = cs.region; }
                Log(Fmt(L"正在搜索可用节点…信号穿越了大气层", cs.name));
                Log(Fmt(L"已轮换到：%s · 出口 %s · 标称延迟 %s", cs.name, cs.region, PingText(cs.ping).c_str()));
                if (g_cosmicIdx == 0)     Log(L"月球节点：此处无大气，建议携带耳机，否则没人听到你的丢包。");
                else if (g_cosmicIdx == 1) Log(L"火星节点：NASA 表示与本机无光纤直连，延迟受公转影响。");
                else                       Log(L"深空节点：光都要走很久，追番请提前缓冲。");
            } else {
                g_cosmicIdx = -1;
                int old = g_selServer;
                do { g_selServer = RndI(0, kServerCount - 1); } while (g_selServer == old && kServerCount > 1);
                if (g_connected) { g_vip = MakeFakeIP(); g_country = kServers[g_selServer].region; }
                Log(Fmt(L"已轮换到：%s，新的虚拟 IP：%s", kServers[g_selServer].name, g_vip.c_str()));
            }
            return true; }
        case ID_CLEARLOG:
            g_logs.clear(); g_logTop = 0;
            Log(L"日志已清空");
            return true;
        case ID_NEWIP:
            if (!g_connected) {
                Log(L"当前未连接，无法分配虚拟 IP —— 请先点“立即连接”");
                return true;
            }
            g_vip = MakeFakeIP();
            Log(Fmt(L"已重新分配虚拟 IP：%s", g_vip.c_str()));
            return true;
        case ID_COPYIP:
            CopyText(L"幻连 VPN 演示版：本程序不含任何网络代码，所有节点/延迟/IP/速率均为界面随机显示。");
            Log(L"说明文本已写入剪贴板");
            return true;
        case ID_LOGCOPY: {
            std::wstring all;
            for (size_t i = 0; i < g_logs.size(); ++i) { all += g_logs[i]; all += L"\r\n"; }
            CopyText(all);
            Log(L"日志已复制到剪贴板");
            return true; }
        case ID_SRV_UP:   g_srvTop = imax(0, g_srvTop - 1); return true;
        case ID_SRV_DOWN: g_srvTop = imin(imax(0, kServerCount - 6), g_srvTop + 1); return true;
        case ID_LOGUP:    g_logTop = imax(0, g_logTop - 1); return true;
        case ID_LOGDOWN:  g_logTop = g_logTop + 1; return true;
        case ID_SRV_CONNECT:
            if (g_connected) { DoDisconnect(); }
            StartConnect();
            return true;
        case ID_SRV_FAV:
            g_cosmicIdx = -1;
            g_selServer = RndI(0, kServerCount - 1);
            Log(Fmt(L"随机推荐（假算法）：%s", kServers[g_selServer].name));
            return true;
        case ID_PORT_EDIT:
            if (!g_portEdit) g_portBuf = Fmt(L"%d", g_port);
            g_portEdit = true;
            Log(L"服务端口进入输入模式，可直接敲数字（回车确认 / Esc 取消）");
            return true;
        case ID_PORT_DN:
            if (g_portEdit) CommitPort();
            g_port = imax(1, g_port - 1);
            g_portBuf = Fmt(L"%d", g_port);
            return true;
        case ID_PORT_UP:
            if (g_portEdit) CommitPort();
            g_port = imin(65535, g_port + 1);
            g_portBuf = Fmt(L"%d", g_port);
            return true;
        case ID_MTU_DN:  g_mtu = imax(576, g_mtu - 10); return true;
        case ID_MTU_UP:  g_mtu = imin(1500, g_mtu + 10); return true;
    }
    return false;
}

static void MtuFromMouse(float mx) {
    float lx = 16 + 20, lw = (float)WIN_W - 32 - 40;
    float sx = lx + 112, sw = lw - 280;
    float f = (mx - sx) / sw;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    g_mtu = 576 + (int)(f * (1500 - 576));
}

// ---------------------------------------------------------- 窗口过程
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_PAINT:  OnPaint(); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_TIMER:
            if (wp == 1) { OnTimer(); return 0; }
            break;
        case WM_MOUSEMOVE: {
            float mx = (float)GET_X_LPARAM(lp), my = (float)GET_Y_LPARAM(lp);
            if (g_dragActive >= 0.0f) { MtuFromMouse(mx); InvalidateRect(hwnd, NULL, FALSE); return 0; }
            const Hit* h = HitTest(mx, my);
            SetCursor(LoadCursor(NULL, (h && h->id != ID_NONE) ? IDC_HAND : IDC_ARROW));
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            SetForegroundWindow(hwnd);
            float mx = (float)GET_X_LPARAM(lp), my = (float)GET_Y_LPARAM(lp);
            const Hit* h = HitTest(mx, my);
            bool onPort = (h && h->id == ID_PORT_EDIT);
            if (g_portEdit && !onPort) CommitPort();
            if (!h && my < TOPBAR - 2) {
                ReleaseCapture();
                SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                return 0;
            }
            if (!h) { InvalidateRect(hwnd, NULL, FALSE); return 0; }
            if (h->id == ID_MTU_KNOB) { SetCapture(hwnd); g_dragActive = 0.0f; MtuFromMouse(mx); return 0; }
            if (HandleHit(h->id)) InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_LBUTTONUP:
            if (g_dragActive >= 0.0f) { ReleaseCapture(); g_dragActive = -1.0f; }
            break;
        case WM_CHAR: {
            // 端口输入态：只接受数字、退格、回车
            if (!g_portEdit) break;
            wchar_t ch = (wchar_t)wp;
            if (ch >= L'0' && ch <= L'9') {
                if (g_portBuf.size() < 5) { g_portBuf += ch; InvalidateRect(hwnd, NULL, FALSE); }
                return 0;
            }
            if (ch == 8) {                       // Backspace
                if (!g_portBuf.empty()) g_portBuf.erase(g_portBuf.size() - 1);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            if (ch == 13) { CommitPort(); InvalidateRect(hwnd, NULL, FALSE); return 0; }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            int d = (GET_WHEEL_DELTA_WPARAM(wp) > 0) ? -1 : 1;
            if (g_tab == 1) g_srvTop = imin(imax(0, kServerCount - 6), imax(0, g_srvTop + d));
            else if (g_tab == 4) g_logTop = imax(0, g_logTop + d);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_KEYDOWN:
            if (g_portEdit) {
                if (wp == VK_ESCAPE) { CancelPort(); InvalidateRect(hwnd, NULL, FALSE); return 0; }
                if (wp == VK_RETURN) { CommitPort(); InvalidateRect(hwnd, NULL, FALSE); return 0; }
                if (wp == VK_BACK)   { if (!g_portBuf.empty()) g_portBuf.erase(g_portBuf.size() - 1);
                                       InvalidateRect(hwnd, NULL, FALSE); return 0; }
            }
            if (wp == VK_SPACE) { ToggleConnect(); InvalidateRect(hwnd, NULL, FALSE); return 0; }
            if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            break;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = (MINMAXINFO*)lp;
            mmi->ptMinTrackSize.x = WIN_W; mmi->ptMinTrackSize.y = WIN_H;
            mmi->ptMaxTrackSize.x = WIN_W; mmi->ptMaxTrackSize.y = WIN_H;
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------- 入口
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nShow) {
    // 单实例保护：已在运行就把它唤到前台，不再开第二个窗口
    HANDLE hMutex = CreateMutexW(NULL, FALSE, L"PhantomLinkFakeVPN_SingleInstance");
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND old = FindWindowW(L"PhantomLinkFakeVPNWnd", NULL);
        if (old) {
            if (IsIconic(old)) ShowWindow(old, SW_RESTORE);
            SetForegroundWindow(old);
        }
        CloseHandle(hMutex);
        return 0;
    }

    SetProcessDPIAware();
    g_rng = new std::mt19937((unsigned)(GetTickCount64() ^ (unsigned long long)time(NULL)));

    GdiplusStartupInput gsi;
    GdiplusStartup(&g_gdipToken, &gsi, NULL);

    // 优先使用内嵌的 exe 图标资源（与顶栏 logo 同款）
    g_hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    if (!g_hIcon) g_hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    if (!g_hIcon) g_hIcon = LoadIcon(NULL, IDI_APPLICATION);

    // 资源缺失时的兜底：程序内画一个圆角图标
    if (!g_hIcon) {
        Bitmap ib(32, 32, PixelFormat32bppARGB);
        Graphics ig(&ib); ig.SetSmoothingMode(SmoothingModeAntiAlias);
        ig.Clear(Color(0, 0, 0, 0));
        GraphicsPath p; p.AddEllipse(2, 2, 28, 28);
        PathGradientBrush pgb(&p);
        pgb.SetCenterColor(Hex(0x19E3C6));
        Color bc[1] = { Hex(0x2E9BFF) };
        INT bcCnt = 1; pgb.SetSurroundColors(bc, &bcCnt);
        ig.FillPath(&pgb, &p);
        Pen wp2(Hex(0xFFFFFF, 240), 2.6f); wp2.SetStartCap(LineCapRound); wp2.SetEndCap(LineCapRound);
        ig.DrawArc(&wp2, 10, 11, 12, 12, 40, 260);
        ig.DrawLine(&wp2, 16, 7, 16, 14);
        HBITMAP hb = NULL;
        if (ib.GetHBITMAP(Color(0, 0, 0, 0), &hb) == Ok) {
            ICONINFO ii; ZeroMemory(&ii, sizeof(ii));
            ii.fIcon = TRUE; ii.hbmColor = hb; ii.hbmMask = hb;
            g_hIcon = CreateIconIndirect(&ii);
            DeleteObject(hb);
        }
    }

    WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"PhantomLinkFakeVPNWnd";
    wc.hIcon = g_hIcon;
    wc.hIconSm = g_hIcon;
    RegisterClassExW(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    int px = imax(0, (sw - WIN_W) / 2), py = imax(0, (sh - WIN_H) / 2 - 20);

    g_hwnd = CreateWindowExW(
        WS_EX_APPWINDOW, wc.lpszClassName,
        L"幻连 VPN（演示版）· 无任何真实网络功能",
        WS_POPUP | WS_VISIBLE, px, py, WIN_W, WIN_H,
        NULL, NULL, hInst, NULL);

    HRGN rgn = CreateRoundRectRgn(0, 0, WIN_W + 1, WIN_H + 1, (int)RADIUS * 2, (int)RADIUS * 2);
    SetWindowRgn(g_hwnd, rgn, TRUE);
    DeleteObject(rgn);

    if (g_hIcon) {
        SendMessage(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_hIcon);
        SendMessage(g_hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_hIcon);
    }

    for (int i = 0; i < 24; ++i) g_hist.push_back(0.0f);
    Log(L"幻连 VPN 演示版已启动。");
    Log(L"再次说明：这是一个「假装」的 VPN，没有网络模块、没有加密隧道，什么都不会真的发生。");
    Log(L"随便点，界面上的按钮和动画都是给你玩的。");

    SetTimer(g_hwnd, 1, 33, NULL);
    ShowWindow(g_hwnd, nShow ? nShow : SW_SHOW);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(g_gdipToken);
    delete g_rng;
    if (hMutex) CloseHandle(hMutex);
    return (int)msg.wParam;
}
