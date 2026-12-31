// Standalone Win64 entry point. Uses the stock Unreal bootstrap with a per-copy profile.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <algorithm>

using std::wstring;
static int fail(const wchar_t* message)
{
    MessageBoxW(nullptr,message,L"雾岸伦敦  /  City 107",MB_OK|MB_ICONWARNING);
    return 1;
}
static bool seed(const wstring& user)
{
    if(!CreateDirectoryW(user.c_str(),nullptr))
        return GetLastError()==ERROR_ALREADY_EXISTS && (GetFileAttributesW(user.c_str())&FILE_ATTRIBUTE_DIRECTORY);
    wstring path=user;
    for(const auto folder : { L"\\Saved", L"\\Config", L"\\Windows" }){
        path+=folder;
        if(!CreateDirectoryW(path.c_str(),nullptr))return false;
    }
    HANDLE file=CreateFileW((path+L"\\GameUserSettings.ini").c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    const char initial[]="[Thames.Traveller]\r\nThirdPerson=True\r\n";
    DWORD count=0;
    const bool ok=WriteFile(file,initial,sizeof(initial)-1,&count,nullptr)&&count==sizeof(initial)-1;
    CloseHandle(file);
    return ok;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int)
{
    wchar_t buf[32768];
    const DWORD n=GetModuleFileNameW(nullptr,buf,32768);
    if(!n||n>=32768)return 1;
    wstring base(buf,n);
    base.resize(base.rfind(L'\\'));
    const wstring work=base+L"\\Game";
    const wstring exe=work+L"\\Thames.exe";
    for(const auto file : {L"\\Thames.exe",L"\\Thames\\Binaries\\Win64\\Thames-Win64-Shipping.exe",L"\\Thames\\Content\\Paks\\Thames-Windows.ucas",L"\\Thames\\Content\\Atlas100\\Surfaces.bin",L"\\Thames\\Content\\Atlas100\\Town104.bin",L"\\Thames\\Content\\Atlas100\\Signals105.bin",L"\\Thames\\Content\\Atlas100\\Quay105.bin",L"\\Thames\\Content\\Paks\\Thames-Windows.utoc",L"\\Thames\\Content\\Paks\\Thames-Windows.pak"})
        if(GetFileAttributesW((work+file).c_str())==INVALID_FILE_ATTRIBUTES)
            return fail(L"请先完整解压全部文件，保留 Game 文件夹。请勿直接在压缩包内运行。\nExtract all files before playing. Keep the Game folder next to this launcher.");
    for(int i=1;i<=9;++i){
        const wstring plan=work+L"\\Thames\\Content\\Atlas100\\Plan106_"+std::to_wstring(i)+L".bin";
        const DWORD attr=GetFileAttributesW(plan.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES || (attr&FILE_ATTRIBUTE_DIRECTORY))
            return fail(L"未找到完整的赛道与赛事界面。请把 City 107 完整解压到新文件夹。\nExtract the entire City 107 archive into a new folder.");
    }
    wstring command=L"\""+exe+L"\" -dx12 -NoSplash";
    const wstring extra=args?args:L"";
    if(extra.find(L"-UserDir=")==wstring::npos){
        wstring user=base+L"\\Player";
        if(!seed(user))
            return fail(L"无法创建本地存档。请解压到可写目录，例如 D:\\Games。\nExtract the game to a writable location.");
        std::replace(user.begin(),user.end(),L'\\',L'/');
        command+=L" -UserDir=\""+user+L"\"";
    }
    if(!extra.empty())command+=L" "+extra;
    STARTUPINFOW si{};si.cb=sizeof(si);
    PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,work.c_str(),&si,&pi))
        return fail(L"无法打开游戏。请确认文件已完整解压并安装了 x64 运行库。\nCannot start the game. Check the extracted files and x64 runtime.");
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
