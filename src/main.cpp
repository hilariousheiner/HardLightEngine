#include "HLEngine.h"

#include <SDL3/SDL_log.h>

#include <sqlite3.h>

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
    hlEngine.MainLoop();
    hlEngine.Terminate();
    return 0;
}