// Owner: Adib Rouf
#include "core/Quote.h"

double Quote::changePct() const {
    if (prevClose == 0.0) {
        return 0.0;
    }
    return (last - prevClose) / prevClose * 100.0;
}
