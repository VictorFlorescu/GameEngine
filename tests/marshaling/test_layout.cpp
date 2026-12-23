#include <Engine/Types.h>
#include <cassert>
#include <cstddef>
#include <cstdio>

int main() {
    // Verify sizes
    assert(sizeof(Vec3) == 12);
    assert(sizeof(Quat) == 16);
    assert(sizeof(Transform3D) == 12 + 16 + 12); // 40 bytes

    // Verify offsets
    Transform3D t = {};
    assert(offsetof(Transform3D, position) == 0);
    assert(offsetof(Transform3D, rotation) == 12);
    assert(offsetof(Transform3D, scale) == 28);

    printf("C++ layout OK: Transform3D=%zu bytes\n", sizeof(Transform3D));
    return 0;
}
