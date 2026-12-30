#pragma once
#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <cstddef>

namespace udiPersist28 {
inline bool writeInt(const wchar_t* path,const wchar_t* key,int value){
    wchar_t b[32];swprintf_s(b,L"%d",value);
    return WritePrivateProfileStringW(L"tuning",key,b,path)!=FALSE;
}
struct Guard {
    SRWLOCK* lock;
    explicit Guard(SRWLOCK& l):lock(&l){AcquireSRWLockExclusive(lock);}
    ~Guard(){ReleaseSRWLockExclusive(lock);}
    Guard(const Guard&)=delete;Guard& operator=(const Guard&)=delete;
};
template<size_t N> struct Store {
    explicit Store(const wchar_t* file):path(file){}
    const wchar_t* path;
    SRWLOCK lock=SRWLOCK_INIT;
    struct Entry{const wchar_t* key=nullptr;int value=0;bool pending=false;};
    Entry entries[N]{};
    bool one(size_t i){
        auto& e=entries[i];
        if(!e.pending)return true;
        if(!writeInt(path,e.key,e.value))return false;
        e.pending=false;return true;
    }
    bool set(size_t index,const wchar_t* key,int value){
        if(index>=N||!key)return false;
        Guard g(lock);
        entries[index]={key,value,true};
        return one(index);
    }
    bool flushUnlocked(){
        bool result=true;for(size_t i=0;i<N;++i)if(!one(i))result=false;
        return result;
    }
    bool flush(){Guard g(lock);return flushUnlocked();}
    bool pending(){Guard g(lock);for(const auto& e:entries)if(e.pending)return true;return false;}
    // Save an explicitly confirmed calibration as one file replacement.
    // Unknown keys and sections are preserved. Ordinary settings are flushed first.
    bool calibration(const wchar_t* const* keys,const int* values,size_t count){
        Guard g(lock);
        if(!flushUnlocked()||!keys||!values||!count)return false;
        wchar_t temp[1024];
        if(swprintf_s(temp,L"%ls.calibration.%lu.tmp",path,GetCurrentProcessId())<0)return false;
        // Flush the Windows INI cache before reading/copying the existing file.
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,path);
        if(!CopyFileW(path,temp,TRUE)){
            if(GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
            HANDLE h=CreateFileW(temp,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(h==INVALID_HANDLE_VALUE)return false;
            CloseHandle(h);
        }
        bool ok=true;
        for(size_t i=0;i<count;++i)if(!writeInt(temp,keys[i],values[i])){ok=false;break;}
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,temp);
        if(ok)ok=MoveFileExW(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
        if(!ok)DeleteFileW(temp);
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,path);
        return ok;
    }
};
}
