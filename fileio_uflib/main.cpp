#include <CToken.h>
#include "CTreeNode.h"
#include <UFLCalls.h>

#include <climits>
#include <cstdio>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

#ifdef _WIN32
bool APIENTRY DllMain(HANDLE, DWORD, LPVOID)
{
    return true;
}
#endif

namespace
{
    // UFL integers contain int values, not native pointers. Keep FILE* objects
    // private to the extension and return stable integer handles to scripts.
    struct FileCloser
    {
        void operator()(FILE* file) const noexcept { std::fclose(file); }
    };
    using FilePtr = std::unique_ptr<FILE, FileCloser>;
    std::map<int, FilePtr> files;
    int nextHandle = 0;

    CVariable* integer(int value)
    {
        auto result = std::make_unique<CVariable>(0, EVT_INT);
        result->Value = new int(value);
        return result.release();
    }

    CVariable* stringValue(const std::string& value)
    {
        // stringc stores its length in a signed int (including the terminator).
        if (value.size() >= INT_MAX)
            throw std::runtime_error("fileio: string exceeds UFL size limit.");
        auto result = std::make_unique<CVariable>(0, EVT_STRING);
        result->Value = new stringc(value.data(), static_cast<int>(value.size()));
        return result.release();
    }

    CVariable* argument(CCallFunc* cf, unsigned int index, E_VARIABLE_TYPE type,
                        const char* name)
    {
        if (!cf || cf->Params.size() <= index || !cf->Params[index] ||
            cf->Params[index]->Type != type || !cf->Params[index]->Value)
            throw std::runtime_error(std::string(name) + ": missing or invalid argument.");
        return cf->Params[index];
    }

    int fileHandle(CCallFunc* cf, const char* name)
    {
        return *static_cast<int*>(argument(cf, 0, EVT_INT, name)->Value);
    }

    FILE* getFile(CCallFunc* cf, const char* name)
    {
        const auto it = files.find(fileHandle(cf, name));
        if (it == files.end())
            throw std::runtime_error(std::string(name) + ": invalid or closed file handle.");
        return it->second.get();
    }

    template <typename T>
    T readNumber(FILE* file, const char* name)
    {
        T value{};
        if (std::fread(&value, sizeof(value), 1, file) != 1)
            throw std::runtime_error(std::string(name) + ": incomplete numeric read.");
        return value;
    }
}

UFLLIB_API CVariable* file_open(CTreeNode*, CCallFunc* cf)
{
    const auto& fname = *static_cast<stringc*>(argument(cf, 0, EVT_STRING, "file_open")->Value);
    const auto& access = *static_cast<stringc*>(argument(cf, 1, EVT_STRING, "file_open")->Value);

    // A failed open is a normal result and returns integer zero.
    FilePtr file(std::fopen(fname.c_str(), access.c_str()));
    if (!file)
        return integer(0);

    if (nextHandle == INT_MAX)
        throw std::runtime_error("file_open: file handle limit reached.");
    const int handle = ++nextHandle;
    auto result = std::make_unique<CVariable>(0, EVT_INT);
    auto value = std::make_unique<int>(handle);
    files.emplace(handle, std::move(file));
    result->Value = value.release();
    return result.release();
}

UFLLIB_API CVariable* file_close(CTreeNode*, CCallFunc* cf)
{
    const auto it = files.find(fileHandle(cf, "file_close"));
    if (it == files.end())
        throw std::runtime_error("file_close: invalid or closed file handle.");

    FILE* file = it->second.release();
    files.erase(it);
    if (std::fclose(file) != 0)
        throw std::runtime_error("file_close: failed to close file.");
    return nullptr;
}

UFLLIB_API CVariable* file_readStr(CTreeNode*, CCallFunc* cf)
{
    FILE* file = getFile(cf, "file_readStr");
    const int size = *static_cast<int*>(argument(cf, 1, EVT_INT, "file_readStr")->Value);
    if (size < 0)
        throw std::runtime_error("file_readStr: size cannot be negative.");

    // Read in chunks, so requesting more bytes than remain in the file does
    // not require allocating the entire requested size.
    std::string value;
    char buffer[8192];
    size_t remaining = static_cast<size_t>(size);
    while (remaining != 0)
    {
        const size_t requested = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
        const size_t count = std::fread(buffer, 1, requested, file);
        if (count >= static_cast<size_t>(INT_MAX) - value.size())
            throw std::runtime_error("file_readStr: string exceeds UFL size limit.");
        value.append(buffer, count);
        remaining -= count;
        if (count < requested)
            break;
    }
    if (std::ferror(file))
        throw std::runtime_error("file_readStr: file read failed.");
    return stringValue(value);
}

UFLLIB_API CVariable* file_writeStr(CTreeNode*, CCallFunc* cf)
{
    FILE* file = getFile(cf, "file_writeStr");
    const auto& str = *static_cast<stringc*>(argument(cf, 1, EVT_STRING, "file_writeStr")->Value);
    const auto size = static_cast<size_t>(str.size());
    if (std::fwrite(str.c_str(), 1, size, file) != size)
        throw std::runtime_error("file_writeStr: file write failed.");
    return nullptr;
}

UFLLIB_API CVariable* file_size(CTreeNode*, CCallFunc* cf)
{
    FILE* file = getFile(cf, "file_size");
    const long position = std::ftell(file);
    if (position < 0 || std::fseek(file, 0, SEEK_END) != 0)
        throw std::runtime_error("file_size: unable to seek in file.");
    const long size = std::ftell(file);
    if (std::fseek(file, position, SEEK_SET) != 0)
        throw std::runtime_error("file_size: unable to restore file position.");
    if (size < 0 || size > INT_MAX)
        throw std::runtime_error("file_size: size is unavailable or exceeds UFL integer range.");
    return integer(static_cast<int>(size));
}

UFLLIB_API CVariable* file_readNTStr(CTreeNode*, CCallFunc* cf)
{
    FILE* file = getFile(cf, "file_readNTStr");
    std::string value;
    int c;
    while ((c = std::fgetc(file)) != EOF && c != 0)
    {
        if (value.size() >= static_cast<size_t>(INT_MAX) - 1)
            throw std::runtime_error("file_readNTStr: string exceeds UFL size limit.");
        value += static_cast<char>(c);
    }
    if (std::ferror(file))
        throw std::runtime_error("file_readNTStr: file read failed.");
    return stringValue(value);
}

UFLLIB_API CVariable* file_readInt(CTreeNode*, CCallFunc* cf)
{
    return integer(readNumber<int>(getFile(cf, "file_readInt"), "file_readInt"));
}

UFLLIB_API CVariable* file_readFloat(CTreeNode*, CCallFunc* cf)
{
    const float value = readNumber<float>(getFile(cf, "file_readFloat"), "file_readFloat");
    auto result = std::make_unique<CVariable>(0, EVT_FLOAT);
    result->Value = new float(value);
    return result.release();
}
