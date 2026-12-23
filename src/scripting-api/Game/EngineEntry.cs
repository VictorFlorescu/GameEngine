using Engine;
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace Game {

    public interface IGame {
        void Initialize();
        void Update(float dt);
        void Shutdown();
    }

    [AttributeUsage(AttributeTargets.Class)]
    public class EngineEntryAttribute : Attribute { }

    // hostfxr resolves static methods, so Initialize/Update/Shutdown are static
    // entry points that forward to the singleton IGame instance.
    [EngineEntry]
    public class GameEntry : IGame {
        private static GameEntry? s_instance;
        private readonly List<ScriptSystem> _systems = new();

        [UnmanagedCallersOnly]
        public static void Initialize() {
            s_instance ??= new GameEntry();
            ((IGame)s_instance).Initialize();
        }

        [UnmanagedCallersOnly]
        public static void Update(float dt) {
            ((IGame?)s_instance)?.Update(dt);
        }

        [UnmanagedCallersOnly]
        public static void Shutdown() {
            ((IGame?)s_instance)?.Shutdown();
            s_instance = null;
        }

        void IGame.Initialize() {
            Console.WriteLine("[Game] Initialize");
            _systems.Add(new EmptySystem());
            foreach (var sys in _systems) {
                sys.OnSceneLoad(default);
            }
        }

        void IGame.Update(float dt) {
            foreach (var sys in _systems) {
                sys.OnUpdate(dt);
            }
        }

        void IGame.Shutdown() {
            Console.WriteLine("[Game] Shutdown");
            foreach (var sys in _systems) {
                sys.OnSceneUnload(default);
            }
            _systems.Clear();
        }
    }
}
