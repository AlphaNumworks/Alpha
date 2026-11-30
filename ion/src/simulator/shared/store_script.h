#ifndef ION_SIMULATOR_STORE_SCRIPT_H
#define ION_SIMULATOR_STORE_SCRIPT_H

#include <vector>
#include "main.h"

namespace Ion {
namespace Simulator {
namespace StoreScript {

// NOTE: Sprites must be saved because it can be needed by python scripts
void loadSprites(Args * arguments);
void saveSprites(void);

void loadPython(Args * arguments);
void savePython(void);

}
}
}

#endif
