using System.Runtime.InteropServices;

namespace Engine {
    // Blittable math structs (exact layout match C++ include/Engine/Types.h)
    [StructLayout(LayoutKind.Sequential)]
    public struct Vec2 { public float X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Vec3 { public float X, Y, Z; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Vec4 { public float X, Y, Z, W; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Quat { public float X, Y, Z, W; }
    [StructLayout(LayoutKind.Sequential)]
    public unsafe struct Mat4 { public fixed float M[16]; }

    [StructLayout(LayoutKind.Sequential)]
    public struct Transform2D { public Vec2 Position; public float Rotation; public Vec2 Scale; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Transform3D { public Vec3 Position; public Quat Rotation; public Vec3 Scale; }

    [StructLayout(LayoutKind.Sequential)]
    public struct Color { public byte R, G, B, A; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public float X, Y, W, H; }

    public readonly struct SceneHandle {
        public readonly ulong Value;
        public SceneHandle(ulong v) => Value = v;
    }
}
