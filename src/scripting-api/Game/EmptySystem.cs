using Engine;

namespace Game {
    // Test system - does nothing, proves Update is called
    public class EmptySystem : ScriptSystem {
        public override void OnUpdate(float dt) {
            // Empty - just proves the call chain works
        }
    }
}
