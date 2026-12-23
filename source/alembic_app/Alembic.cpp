#include "pch.h"

#include <iostream>
#include <assert.h>

#include "Reader.h"
#include "Record.h"
#include "Alembic.h"
#include "xmlUtils.h"

#include <stdio.h>

RecordsCollection records_map;

// Args example:
// "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Morrowind\\Data Files\\Morrowind.esm"  "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Morrowind\\Data Files\\Tribunal.esm" "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Morrowind\\Data Files\\Bloodmoon.esm"
int main(int argc, char* argv[])
{
    if (argc < 3)
        return 1;

    // read esm
    for (int idx = 1; idx < argc; ++idx)
    {
        std::string filepath(argv[idx]);
        bool success = ReadBinESMToMap(filepath, records_map);
        assert(success);
        if (!success)
            return 1;
    }

    bool res = false;

    // make spell effects and igridients data structures

    // read from input what potion is requested to make

    // generate all possible recipes of this potion

    // print them into console

    if (!res)
    {
        std::cout << "Run Failed!\n";
        return 1;
    }

    std::cout << "Run Completed!\n";
    return 0;
}
