#include <assert.h>
#include <stdio.h>
#include "ds/orange_music.h"
int main(void) {
    int node, row;
    for (int gym = 5; gym <= 8; ++gym) {
        for (int b = 0; b < 2; ++b) {
            assert(OrangeMusicSelection(gym, b, &node, &row));
            assert(node == ORANGE_MUSIC_AZALEA && row == b);
        }
        assert(OrangeMusicSelection(gym, 2, &node, &row));
        assert(node == ORANGE_MUSIC_MISTY && row == 0);
        assert(!OrangeMusicSelection(gym, 3, &node, &row));
        assert(!OrangeMusicSelection(gym, -1, &node, &row));
    }
    assert(OrangeMusicSelection(9, 0, &node, &row));
    assert(node == ORANGE_MUSIC_LANCE && row == 0);
    assert(!OrangeMusicSelection(9, 1, &node, &row));
    assert(!OrangeMusicSelection(4, 0, &node, &row));
    assert(!OrangeMusicSelection(10, 0, &node, &row));
    puts("Orange League native music routing passed");
    return 0;
}
