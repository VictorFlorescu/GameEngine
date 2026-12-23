using System;
using Engine;

class Program {
    static int Main() {
        try {
            ref var t = ref EngineAPI.GetComponent<Transform3D>(new Entity(0));
            Console.WriteLine("FAIL: GetComponent(null handle) did not throw");
            return 1;
        } catch (InvalidOperationException) {
            Console.WriteLine("PASS: GetComponent throws on null native pointer");
        }
        try {
            ref var t = ref EngineAPI.AddComponent<Transform3D>(new Entity(0));
            Console.WriteLine("FAIL: AddComponent(null handle) did not throw");
            return 1;
        } catch (InvalidOperationException) {
            Console.WriteLine("PASS: AddComponent throws on null native pointer");
        }
        return 0;
    }
}
