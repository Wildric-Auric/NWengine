#include "Utilities.h"

std::string ToSingleBackSlash(const std::string& dir) {
	std::string ret = "";
	bool		v	= 0;
	for(char c : dir) {
		if(v && c == '\\')
			continue;
		if(c == '\\') {
			v = 1;
			ret += c;
			continue;
		}
		ret += c;
		v = 0;
	}
	return ret;
}

std::string ToDoubleBackSlash(const std::string& dir) {
	std::string ret = "";
	bool		v	= 0;
	for(char c : dir) {
		if(v && c == '\\')
			continue;
		if(c == '\\') {
			v = 1;
			ret += "\\\\";
			continue;
		}
		ret += c;
		v = 0;
	}
	return ret;
}

std::string GetFileName(const std::string& path, std::string* bFilename, std::string* bExtension, std::string* bRoot, char separator) {
	std::string filename  = "";
	std::string extension = "";
	std::string root	  = "";
	bool		state	  = 0;
	bool		slash	  = 0;
	for(auto chr : path) {
		if(chr == '.') {
			filename += extension;
			extension = "";
			state	  = 1;
			slash	  = 0;
		}
		if(chr == '\\' || chr == '/') {
			if(slash)
				continue;
			root += filename + extension + separator;
			filename  = "";
			extension = "";
			slash	  = 1;
			continue;
		}
		slash = 0;
		if(!state)
			filename += chr;
		else
			extension += chr;
	}
	if(bFilename != nullptr)
		*bFilename = filename;
	if(bExtension != nullptr)
		*bExtension = extension;
	if(bRoot != nullptr)
		*bRoot = root;
	return filename + extension;
}

#ifdef _WIN32

#include <shlobj.h>
#include <wchar.h>
#include <windows.h>
#include <codecvt>
#include <locale>

bool GetEnvVar(const char* var, std::string* outStr) {
	DWORD s = GetEnvironmentVariable(var, 0, 0);
	if(s <= 0)
		return 0;
	*outStr = std::string(s, ' ');
	s		= GetEnvironmentVariable(var, &((*outStr)[0]), s);
	if(s <= 0)
		return 0;
	outStr->pop_back();
	return 1;
}

void GetSystemFontDir(std::string* out) {
	char path[MAX_PATH];
	if(SHGetFolderPathA(nullptr, CSIDL_FONTS, nullptr, 0, path) != S_OK)
		return;
	*out = std::string(path) + "\\";
}

void GetSystemFontDirALT(std::string* out) {
	GetEnvVar("USERPROFILE", out);
	*out += "\\AppData\\Local\\Microsoft\\Windows\\Fonts\\";
}

void GetSystemDefaultFont(std::string* out) {
    GetSystemFontDir(out);
    *out += std::string("Arial.ttf");
}

void DllHandle::Load(const char* filename) {
	int a = sizeof(HMODULE);
	h	  = LoadLibrary(filename);
	if(!h || h == INVALID_HANDLE_VALUE) {
		h = nullptr;
		printf("Cannot load DLL\n");
	}
}

void* DllHandle::Get() { return h; }

void DllHandle::Free() {
	if(h)
		FreeLibrary((HINSTANCE)h);
}

void* GetDllFunction(DllHandle* dll, const char* functionName) { return (void*)GetProcAddress((HINSTANCE)dll->Get(), functionName); }

std::vector<std::string> GetDirFiles(const std::string& directory, const std::string& extensionFilter) {
	WIN32_FIND_DATAA findData;
	HANDLE			 hFind = INVALID_HANDLE_VALUE;

	std::string				 path = directory + "\\*";
	std::vector<std::string> dirList;

	hFind = FindFirstFileA(path.c_str(), &findData);

	if(hFind == INVALID_HANDLE_VALUE)
		return {};

	bool first = 0;
	while(FindNextFileA(hFind, &findData) != 0) {
		if(!first) {
			first = 1;
			continue;
		}
		std::string filename = findData.cFileName;
		if(extensionFilter != "") {
			std::string extension = "";
			GetFileName(filename, nullptr, &extension, 0, '/');
			if(extension == extensionFilter)
				dirList.push_back(filename);
			continue;
		}
		dirList.push_back(filename);
	}

	FindClose(hFind);
	return dirList;
}

bool GetNextFile(NWFile* file, const char*) {
    WIN32_FIND_DATAA fd; 
    bool ret;
    if (!file->handle || file->handle == INVALID_HANDLE_VALUE) return 0; 
    ret = FindNextFileA(file->handle, &fd);
    if (!ret) {
        FindClose(file->handle);
        file->handle = INVALID_HANDLE_VALUE;
        return 0;
    }
    file->isDir  = fd.dwFileAttributes == FILE_ATTRIBUTE_DIRECTORY; 
    memcpy(file->name, fd.cFileName, 256);
    return ret;
}

bool DestroyFile(NWFile* file) {
    if ((long long)file->handle <= 0) 
        return 0;
    FindClose(file->handle);
    file->handle = 0;
    return 1;
}

bool GetFirstFile(NWFile* file, const char* path) {
    WIN32_FIND_DATAA fd; 
	std::string	path2 = path + std::string("\\*");
    file->handle = INVALID_HANDLE_VALUE;
    file->handle = FindFirstFileA(path2.c_str(), &fd);
    return file->handle != INVALID_HANDLE_VALUE;
}

std::string GetCurrentDir() {
	char dir[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, dir);
	return std::string(dir) + "\\";
}

std::string GetExePath() {
	char path[MAX_PATH];
	GetModuleFileName(NULL, path, MAX_PATH);
	return std::string(path);
}

int WinPrepType(char* outExt, char* filters[], int filterCount) {
   int i, j;
   int p = 0;
   memcpy(outExt, "File", 4);
   outExt[4] = 0;
   p = 5;
   for (i = 0; i < filterCount; ++i) {
       j = 0;
       while ((*filters)[j]) {
            outExt[p] = (*filters)[j];
            ++p; ++j;
       }
       outExt[p] = 0;
       ++p;
       ++filters;
   }
   outExt[p] = 0;
   return p+1;
}

std::string GetFile(char* exts[], int extsCount) {
	char* filename = (char*)malloc(MAX_PATH);
    char* type     = (char*)malloc(64);
    type[0] = 0;
    WinPrepType(type, exts, extsCount);
	OPENFILENAME ofn;
	ZeroMemory(filename, MAX_PATH);
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner	= NULL;
	ofn.lpstrFilter = type;
	ofn.lpstrFile	= filename;
	ofn.nMaxFile	= MAX_PATH;
	ofn.lpstrTitle	= "Select a File";
	ofn.Flags		= OFN_DONTADDTORECENT | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    std::string ret = "";
	if (GetOpenFileName(&ofn)) {
	     ret = std::string(filename);
	}
    free(type);
    free(filename);
	return ret;
}

std::string SaveAs(char* exts[], int extsCount) {
	char* filename = (char*)malloc(MAX_PATH);
    char* type     = (char*)malloc(64);
    type[0] = 0;
    WinPrepType(type, exts, extsCount);
	OPENFILENAME ofn;
	ZeroMemory(filename, MAX_PATH);
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner	= NULL;
	ofn.lpstrFilter = type;
	ofn.lpstrFile	= filename;
	ofn.nMaxFile	= MAX_PATH;
	ofn.lpstrTitle	= "Save as";
	ofn.Flags		= OFN_DONTADDTORECENT | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    std::string ret = "";
	if(GetSaveFileName(&ofn)) {
        ret = std::string(filename);
	}
    free(type);
    free(filename);
	return ret;
}

bool CopyDirectory(const std::string& dest, const std::string& src) {
	SHFILEOPSTRUCTW s		= {0};
	std::wstring	tempSrc = std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(src) + L"*";
	std::wstring	tempDst = std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(dest);

	WCHAR src0[MAX_PATH + 1];
	WCHAR dest0[MAX_PATH + 1];
	wcscpy_s(src0, MAX_PATH, tempSrc.c_str());
	wcscpy_s(dest0, MAX_PATH, tempDst.c_str());
	src0[lstrlenW(src0) + 1]   = 0;
	dest0[lstrlenW(dest0) + 1] = 0;

	s.wFunc	 = FO_COPY;
	s.fFlags = FOF_SILENT;
	s.pTo	 = dest0;
	s.pFrom	 = src0;

	int res = SHFileOperationW(&s);
	return !res;
}

bool MakeDir(const char* path) { return CreateDirectory(path, NULL); }

bool MakeFile(const char* path) {
	HANDLE h = CreateFileA(path, FILE_READ_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
	if(h == INVALID_HANDLE_VALUE)
		return 0;
	CloseHandle(h);
	return 1;
}

bool FileCopy(const std::string& dest, const std::string& src, bool failIfExists) {
	return CopyFile(src.c_str(), dest.c_str(), failIfExists);
}

bool FileExists(const char* path, bool* isDir) {
	DWORD attrib = GetFileAttributes(path);
	if(attrib == INVALID_FILE_ATTRIBUTES) 
        return 0;
    if (isDir)
        *isDir = attrib & FILE_ATTRIBUTE_DIRECTORY;
	return 1;
}

bool Exec(const char* cmd, char* env) {
	STARTUPINFO			sInfo;
	PROCESS_INFORMATION pInfo;
	ZeroMemory(&sInfo, sizeof(sInfo));
	ZeroMemory(&pInfo, sizeof(pInfo));

	if(!CreateProcess(NULL, (LPSTR)cmd, NULL, NULL, FALSE, 0, env, NULL, &sInfo, &pInfo)) {
		return 0;
	}

	WaitForSingleObject(pInfo.hProcess, INFINITE);
	DWORD exitCode;
	GetExitCodeProcess(pInfo.hProcess, &exitCode);
	CloseHandle(pInfo.hProcess);
	CloseHandle(pInfo.hThread);
	return !exitCode;
}

bool GetVcVarsEnv(std::vector<char>& env) {
	STARTUPINFO			sInfo;
	PROCESS_INFORMATION pInfo;
	ZeroMemory(&sInfo, sizeof(sInfo));
	ZeroMemory(&pInfo, sizeof(pInfo));
#ifdef _WIN64
	char cmd[] = "cmd.exe /C \"vcvars64.bat > nul & set\"";
#else
	char cmd[] = "cmd.exe /C \"vcvars32.bat > nul & set\"";
#endif
	SECURITY_ATTRIBUTES sa;
	sa.nLength				= sizeof(SECURITY_ATTRIBUTES);
	sa.lpSecurityDescriptor = 0;
	sa.bInheritHandle		= TRUE;
	HANDLE rdPipe, wrtPipe;
	CreatePipe(&rdPipe, &wrtPipe, &sa, 0);
	SetHandleInformation(rdPipe, HANDLE_FLAG_INHERIT, 0);
	sInfo.dwFlags	 = STARTF_USESTDHANDLES;
	sInfo.hStdOutput = wrtPipe;
	sInfo.hStdError	 = wrtPipe;

	bool success = CreateProcess(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &sInfo, &pInfo);
	if(!success)
		return 0;
	CloseHandle(wrtPipe);
	env.clear();
	int buffSize = 4096;
	env.resize(buffSize);
	DWORD bytes = 0;
	DWORD ptr	= 0;
	int	  resizeFactor;
	while(ReadFile(rdPipe, env.data() + ptr, buffSize - 1, &bytes, nullptr) && bytes > 0) {
		ptr += bytes;
		resizeFactor = buffSize + ptr;
		if(resizeFactor <= env.size())
			continue;
		env.resize(buffSize + ptr);
	}
	env[ptr] = '\0';
	int i	 = 0;
	int j	 = 0;
	for(int j = 0; j < env.size(); ++j) {
		if(env[j] == '\r' && env[j + 1] == '\n') {
			env[i] = '\0';
			j += 1;
		} else
			env[i] = env[j];
		i++;
	}
	WaitForSingleObject(pInfo.hProcess, INFINITE);
	CloseHandle(pInfo.hProcess);
	CloseHandle(pInfo.hThread);

	return 1;
}

bool FileDelete(const char* name) { return DeleteFile(name); };

bool FileMove(const char* dest, const char* source, bool failIfExists) {
	if(!FileExists(source))
		return 0;
	if(!failIfExists)
		FileDelete(dest);
	return MoveFile(source, dest);
};

#else

#include <dirent.h>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>


void GetSystemFontDir(std::string* out) {
    *out = "/usr/share/fonts/TTF";
}

void GetSystemFontDirALT(std::string* out) {
    *out = "/usr/share/fonts/TTF";
}

void GetSystemDefaultFont(std::string* out) {
    GetSystemFontDir(out);
    *out += "/" + std::string("OpenSans-Bold.ttf");
}


typedef struct dirent dir_entry;
typedef struct stat stat_t;
bool GetFirstFile(NWFile* file, const char* path) {
    DIR* fd;
    stat_t st;
    dir_entry* ent;
    int res;
    fd = opendir(path);
    file->handle = fd;
    return GetNextFile(file, path);
}

bool GetNextFile(NWFile* file, const char* root) {
    stat_t st;
    dir_entry* ent;
    int res;
    DIR* fd = (DIR*)file->handle;
    if (!fd)
        return 0;
    ent = readdir(fd);
    if (!ent) {
        closedir(fd);
        file->handle = 0;
        return 0;
    }
    char* stPath = (char*)malloc(512);
    int rl = strlen(root);
    int nl = strlen(ent->d_name);
    memcpy(stPath, root, rl);
    if (rl && stPath[rl-1] != '/') {
        stPath[rl] = '/';
        rl++;
    }
    memcpy(stPath + rl, ent->d_name, nl);
    stPath[rl + nl] = 0;
    res = stat(stPath, &st);
    free(stPath);
    file->isDir = !res && st.st_mode & S_IFDIR;
    memcpy(file->name, ent->d_name, 256);
    return 1;
}

bool DestroyFile(NWFile* file) {
    if ((long long)file->handle <= 0) 
        return 0;
    closedir((DIR*)file->handle);
    file->handle = 0;
    return 1;
}


void DllHandle::Load(const char* filename) {
    h = dlopen(filename, RTLD_NOW | RTLD_GLOBAL);
    if (!h) {
		printf("Could not load Shared Library: %s\n", filename);
    }
}
	
void DllHandle::Free() {
    if (!h) return;
    dlclose(h);
}

void* DllHandle::Get() { return h; }

void* GetDllFunction(DllHandle* dll, const char* functionName) {
    return dlsym(dll->Get(), functionName);
}

std::string GetCurrentDir() {
    char* path = (char*)malloc(512);
    void* res = getcwd(path, 512);
    if (!res)
        return ""; 
    std::string r = path; 
    free(path);
    return r;
}

std::string GetExePath() {
    char* path = (char*)malloc(512);
    path[0] = 0;
    int n = readlink("/proc/self/exe", path, 512);
    if (n != -1 && n < 512) 
        path[n] = 0;
    std::string ret = path;
    free(path);
    return ret;
}

bool FileExists(const char* path, bool* isDir) {
    struct stat st;
    int v = stat(path, &st);
    if (v) 
        return 0;
    if (isDir)
        *isDir = st.st_mode & S_IFDIR;
    return 1;
}

bool FileMove(const char* dst, const char* source, bool failIfExists) {
    if (failIfExists && FileExists(dst))
        return 0;
    return !rename(source, dst);
}

bool FileDelete(const char* name) {
    return !remove(name);
}

bool MakeFile(const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) 
        return 0;
    fclose(f);
    return 1;
}

static int lrw = 0777;
bool MakeDir(const char* path) {
   return !mkdir(path, lrw);
}

static const char* saveAsKDE       = "kdialog --title \"Save as\" --getsavefilename ./ ";
static const char* selectKDE       = "kdialog --title \"Select a file\" --getopenfilename ./ ";
static const char* saveAsGNOME     = "zenity --title=\"Save as\" --file-selection --save --filename=\"./\" ";
static const char* selectGNOME     = "zenity --title=\"Select a file\" --file-selection --filename=\"./\" ";
static const char* fileFilterKDE   = "\"";
static const char* fileFilterGNOME = "--file-filter=\"";


int GenericDialog(char* cmd, char* filters[], int filterCount, bool save, const char* head, const char* filterHead) {
    int i,j,p;
    p = 0;
    while (head[p]) {
        cmd[p] = head[p];
        ++p;
    }
    if (!filterCount) {
        cmd[p] = 0;
        return p;
    }
    while (*filterHead) {
        cmd[p] = *(filterHead);
        ++filterHead;
        ++p;
    }
    for (i = 0; i < filterCount; ++i) {
        j = 0;
        while ((*filters)[j]) {
            cmd[p] = (*filters)[j];
            ++p; ++j;
        }
        if (i != filterCount - 1) {
            cmd[p] = ' ';
            p++;
        }
        filters++;
    }
    cmd[p]   = '\"';
    cmd[p+1] = 0;
    return p+1;
}

int PipeExAndRead(char* buff, char* cmd) {
    FILE* fd = popen(cmd, "r");
    int i = 0;
    int res = 1;
    if (!fd)
        return 0;
    while (1) {
        res = fread(&buff[i], 1, 1, fd);
        if (!res || res == -1)
            break;
        i++;
    }
    while(i > 0 && (buff[i-1] == ' ' || buff[i-1] == '\n' || buff[i-1] == '\t')) {--i;};
    buff[i] = 0;
    pclose(fd);
    return i;
}

int GetFileScanf(char* val, int maxSize, bool save) {        
    val[0] = 0;                                              
    printf(  "-----Begin input---\n%s", save ? "Save As(Path): ": "Select a file(Path): " );                                   
    fgets(val, maxSize, stdin);                              
    int len = strlen(val);
    printf("\n-----Input End-----\n");                       
    while (len && val[len-1] == '\n') {--len; val[len] = 0;} 
    return len;                                       
}

int LinuxDialogCmp(const char* dsk, char* cmd, char* exts[], int extsCount, bool save) {
    if (!strcmp("KDE", dsk)) {
        const char* baseSaveKDE = save ? saveAsKDE : selectKDE;
        GenericDialog(cmd, exts, extsCount, save, baseSaveKDE, fileFilterKDE);
        return 1;
    }
    if (!strcmp("GNOME", dsk)) {
        const char* baseSaveGNOME = save ? saveAsGNOME: selectGNOME;
        GenericDialog(cmd, exts, extsCount, save, baseSaveGNOME, fileFilterGNOME);
        return 2;
    }
    return 0;
}

std::string LinuxDialog(char* exts[], int extsCount, bool save) {
    const char* dsk = getenv("XDG_CURRENT_DESKTOP");
    char* cmd = (char*)malloc(1024);
    char* path= (char*)malloc(512);
    char* tmp = (char*)malloc(512);
    int   val = 0;
    cmd [0]   = 0;
    path[0]   = 0;
    tmp [0]    = 0;
    char* tmpPtr = tmp;  
    while(*dsk) {
        if (*dsk == ':') { 
            ++dsk; 
            val = LinuxDialogCmp(tmp, cmd, exts, extsCount, save);
            if (val) break;
            tmpPtr  = tmp;
            *tmpPtr = 0;
            continue; 
        }
        *tmpPtr = *dsk;
        ++tmpPtr; *tmpPtr = 0;
        ++dsk;
    }
    if (!val) {
        LinuxDialogCmp(tmp, cmd, exts, extsCount, save);
    }
    if (cmd[0] != 0) {
        PipeExAndRead(path, cmd);
    }
    else {
        GetFileScanf(path, 512, save);
    }
    std::string ret = std::string(path);
    free(cmd);
    free(path);
    free(tmp);
    return ret;
}

std::string GetFile(char* exts[], int extsCount) {
    return LinuxDialog(exts, extsCount, 0);
}

std::string SaveAs(char* exts[], int extsCount) {
    return LinuxDialog(exts, extsCount, 1);
}

#endif
