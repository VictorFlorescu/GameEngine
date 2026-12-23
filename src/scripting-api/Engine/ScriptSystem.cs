namespace Engine {
    // Base class for script systems
    public abstract class ScriptSystem {
        public virtual void OnSceneLoad(SceneHandle scene) { }
        public virtual void OnSceneUnload(SceneHandle scene) { }
        public virtual void OnUpdate(float dt) { }
        public virtual void OnHotReload() { }
    }
}
