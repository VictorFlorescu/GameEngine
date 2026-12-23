using System;
using System.Runtime.InteropServices;
using Engine;

class LayoutTest {
    static void Main() {
        // Verify sizes
        int vec3Size = Marshal.SizeOf<Vec3>();
        int quatSize = Marshal.SizeOf<Quat>();
        int transformSize = Marshal.SizeOf<Transform3D>();

        Console.WriteLine($"C# Vec3={vec3Size}, Quat={quatSize}, Transform3D={transformSize}");

        if (vec3Size != 12) throw new Exception($"Vec3 size mismatch: {vec3Size}");
        if (quatSize != 16) throw new Exception($"Quat size mismatch: {quatSize}");
        if (transformSize != 40) throw new Exception($"Transform3D size mismatch: {transformSize}");

        // Verify offsets
        var transformType = typeof(Transform3D);
        var posField = transformType.GetField("Position");
        var rotField = transformType.GetField("Rotation");
        var scaleField = transformType.GetField("Scale");

        int posOffset = Marshal.OffsetOf<Transform3D>("Position").ToInt32();
        int rotOffset = Marshal.OffsetOf<Transform3D>("Rotation").ToInt32();
        int scaleOffset = Marshal.OffsetOf<Transform3D>("Scale").ToInt32();

        if (posOffset != 0) throw new Exception($"Position offset: {posOffset}");
        if (rotOffset != 12) throw new Exception($"Rotation offset: {rotOffset}");
        if (scaleOffset != 28) throw new Exception($"Scale offset: {scaleOffset}");

        Console.WriteLine("C# layout OK");
    }
}
