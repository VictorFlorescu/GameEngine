using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Engine {

    // Opaque handle (matches EngineEntity in C API)
    public readonly struct Entity : IEquatable<Entity> {
        public readonly ulong Value;
        public Entity(ulong value) => Value = value;
        public bool Equals(Entity other) => Value == other.Value;
        public override bool Equals(object? obj) => obj is Entity e && Equals(e);
        public override int GetHashCode() => Value.GetHashCode();
        public static bool operator ==(Entity a, Entity b) => a.Value == b.Value;
        public static bool operator !=(Entity a, Entity b) => a.Value != b.Value;
        public static implicit operator ulong(Entity e) => e.Value;
        public static explicit operator Entity(ulong v) => new(v);
    }

    // P/Invoke signatures (match include/Engine/*.h exactly)
    internal static class Native {
        private const string DllName = "Engine.dll";

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern Entity Entity_Create();

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Entity_Destroy(Entity entity);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr Entity_Add(Entity entity, uint componentTypeId);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr Entity_Get(Entity entity, uint componentTypeId);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool Entity_Has(Entity entity, uint componentTypeId);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Entity_Remove(Entity entity, uint componentTypeId);

        // Component type IDs (must match include/Engine/ECS.h)
        public const uint COMPONENT_TRANSFORM2D = 1;
        public const uint COMPONENT_TRANSFORM3D = 2;
        public const uint COMPONENT_SPRITE = 3;
        public const uint COMPONENT_RIGIDBODY2D = 4;
        public const uint COMPONENT_RIGIDBODY3D = 5;
        public const uint COMPONENT_BOXCOLLIDER2D = 6;
        public const uint COMPONENT_BOXCOLLIDER3D = 7;
        public const uint COMPONENT_CAMERA2D = 8;
        public const uint COMPONENT_CAMERA3D = 9;
        public const uint COMPONENT_MESHRENDERER = 10;
        public const uint COMPONENT_AUDIOSOURCE = 11;
        public const uint COMPONENT_ANIMATOR2D = 12;
        public const uint COMPONENT_PARTICLEEMITTER = 13;

        // Scripting
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool Script_LoadAssembly(string path);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Script_Update(float deltaTime);
    }

    // High-level wrappers
    public static class EngineAPI {
        public static Entity CreateEntity() => Native.Entity_Create();
        public static void DestroyEntity(Entity e) => Native.Entity_Destroy(e);

        public static unsafe ref T AddComponent<T>(Entity e) where T : unmanaged {
            uint typeId = ComponentTypeId<T>.Value;
            IntPtr ptr = Native.Entity_Add(e, typeId);
            if (ptr == IntPtr.Zero) throw new InvalidOperationException($"Entity {e.Value} could not add component {typeof(T).Name}");
            return ref Unsafe.AsRef<T>(ptr.ToPointer());
        }

        public static unsafe ref T GetComponent<T>(Entity e) where T : unmanaged {
            uint typeId = ComponentTypeId<T>.Value;
            IntPtr ptr = Native.Entity_Get(e, typeId);
            if (ptr == IntPtr.Zero) throw new InvalidOperationException($"Entity {e.Value} has no component {typeof(T).Name}");
            return ref Unsafe.AsRef<T>(ptr.ToPointer());
        }

        public static bool HasComponent<T>(Entity e) where T : unmanaged {
            return Native.Entity_Has(e, ComponentTypeId<T>.Value);
        }

        public static void RemoveComponent<T>(Entity e) where T : unmanaged {
            Native.Entity_Remove(e, ComponentTypeId<T>.Value);
        }
    }

    // Component type ID registry (compile-time, matches C API defines)
    public static class ComponentTypeId<T> {
        public static readonly uint Value = GetTypeId();
        private static uint GetTypeId() {
            if (typeof(T) == typeof(Transform2D)) return Native.COMPONENT_TRANSFORM2D;
            if (typeof(T) == typeof(Transform3D)) return Native.COMPONENT_TRANSFORM3D;
            throw new NotSupportedException($"Component type {typeof(T)} not registered");
        }
    }
}
