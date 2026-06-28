#include "stdafx.h"
#include <string>

namespace {

UINT RimePathCodePage()
{
	const HMODULE rime = GetModuleHandleW(L"rime.dll");
	return rime && GetProcAddress(rime, "rime_get_typeduck_profile_api")
		? CP_UTF8 : CP_ACP;
}

template <size_t Size>
const char* EncodeRimePath(const std::wstring& value, char (&buffer)[Size])
{
	buffer[0] = '\0';
	WideCharToMultiByte(RimePathCodePage(), 0, value.c_str(), -1, buffer,
		static_cast<int>(Size), NULL, NULL);
	return buffer;
}

}  // namespace

std::wstring WeaselUserDataPath() {
	WCHAR path[MAX_PATH] = {0};
	const WCHAR KEY[] = L"Software\\Rime\\TypeDuck";
	HKEY hKey;
	LSTATUS ret = RegOpenKey(HKEY_CURRENT_USER, KEY, &hKey);
	if (ret == ERROR_SUCCESS)
	{
		DWORD len = sizeof(path);
		DWORD type = 0;
		DWORD data = 0;
		ret = RegQueryValueEx(hKey, L"RimeUserDir", NULL, &type, (LPBYTE)path, &len);
		RegCloseKey(hKey);
		if (ret == ERROR_SUCCESS && type == REG_SZ && path[0])
		{
			return path;
		}
	}
	// default location
	ExpandEnvironmentStringsW(L"%AppData%\\TypeDuck", path, _countof(path));
	return path;
}

const char* weasel_shared_data_dir() {
	static char path[MAX_PATH * 4] = {0};
	WCHAR module_path[MAX_PATH] = {0};
	if (!GetModuleFileNameW(NULL, module_path, _countof(module_path)))
		return "";
	std::wstring data_path(module_path);
	const size_t k = data_path.find_last_of(L"/\\");
	if (k == std::wstring::npos)
		return "";
	data_path.replace(k + 1, std::wstring::npos, L"data");
	return EncodeRimePath(data_path, path);
}

const char* weasel_user_data_dir() {
	static char path[MAX_PATH * 4] = {0};
	// librime expects Windows ACP paths; Yune's Rust boundary expects UTF-8.
	return EncodeRimePath(WeaselUserDataPath(), path);
}

std::string GetCustomResource(const char *name, const char *type)
{
    const HINSTANCE module = 0; // main executable
    HRSRC hRes = FindResourceA(module, name, type);
    if ( hRes )
    {
        HGLOBAL hData = LoadResource(module, hRes);
        if ( hData )
        {
            const char *data = (const char*)::LockResource(hData);
            size_t size = ::SizeofResource(module, hRes);

            if ( data && size )
            {
                if ( data[size-1] == '\0' ) // null-terminated string
                    size--;
                return std::string(data, size);
            }
        }
    }

    return std::string();
}
