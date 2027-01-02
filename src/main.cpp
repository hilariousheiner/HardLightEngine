#include "HLEngine.h"

#include <SDL3/SDL_log.h>

#include <cstdint>
#include <fstream>
#include <sqlite3.h>
#include <vector>

static std::vector<char> readFile(const std::string& filename) 
{
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
	if (!file.is_open())
	{
	    throw std::runtime_error("failed to open file!");
	}
	std::vector<char> buffer(file.tellg());
	file.seekg(0, std::ios::beg);
	file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
	file.close();
	return buffer;
}

static std::vector<uint32_t> blobToShaderCode(const void* blob, size_t size)
{
    if (size == 0 || size % sizeof(uint32_t) != 0)
    {
        throw std::runtime_error("Invalid SPIR-V blob size");
    }

    std::vector<uint32_t> code(size / sizeof(uint32_t));
    std::memcpy(code.data(), blob, size);

    return code;
}

int main(int argc, char* argv[])
{
    sqlite3* db = nullptr;

    if (sqlite3_open("examples/example1.hlpk", &db) != SQLITE_OK)
    {
        SDL_Log("Failed to open database: %s.\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return 1;
    }

    const char* getHLPKInfoSQL = "SELECT value FROM hlpkinfo WHERE key = ?;";
    sqlite3_stmt* getHLPKInfoStmt = nullptr;

    if (sqlite3_prepare_v2(db, getHLPKInfoSQL, -1, &getHLPKInfoStmt, nullptr) != SQLITE_OK)
    {
        SDL_Log("Failed to prepare statement: %s.\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return 1;
    }

    sqlite3_bind_text(getHLPKInfoStmt, 1, "name", -1, SQLITE_STATIC);

    if (sqlite3_step(getHLPKInfoStmt) == SQLITE_ROW)
    {
        const unsigned char* value = sqlite3_column_text(getHLPKInfoStmt, 0);
        SDL_Log("Game Name: %s.\n", value);
    }
    else
    {
        SDL_Log("key \"name\" not found in hlpkg file.");
    }

    sqlite3_finalize(getHLPKInfoStmt);
    sqlite3_close(db);

    HardLight::HLEngine hlEngine; 

    if(!hlEngine.Initialize())
    {
        return 1;
    }

    std::vector<char> blob = readFile("slang.spv");
    std::vector<uint32_t> code = blobToShaderCode(blob.data(), blob.size());
    hlEngine.GetVulkanManager()->SetShader(code);

    hlEngine.MainLoop();
    hlEngine.Terminate();
    return 0;
}