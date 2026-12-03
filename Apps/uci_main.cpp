#include "../Search/zobrist.h"
#include "../UCI/uci.h"

int main()
{
    Zobrist::generateSeeds();
    uci_loop();
    return 0;
}
