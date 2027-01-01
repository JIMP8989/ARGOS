using System.Runtime.InteropServices;
internal static class Native {
 private const string Library="argos_engine";
 [StructLayout(LayoutKind.Sequential)] internal struct EngineConfig { public uint StructSize; public uint AbiVersion; public uint MaxFlows; public uint Flags; }
 [DllImport(Library,CallingConvention=CallingConvention.Cdecl)] internal static extern uint argos_abi_version();
 [DllImport(Library,CallingConvention=CallingConvention.Cdecl)] internal static extern int argos_engine_create(in EngineConfig config,out IntPtr engine);
 [DllImport(Library,CallingConvention=CallingConvention.Cdecl)] internal static extern void argos_engine_destroy(IntPtr engine);
}
internal static class Program {
 private const uint ExpectedAbi=0x00020000;
 private static int Main(string[] args) {
  if(args.Length!=1 || args[0]!="self-test") { Console.Error.WriteLine("Usage: argos-control self-test"); return 2; }
  uint abi=Native.argos_abi_version();
  if(abi!=ExpectedAbi) { Console.Error.WriteLine($"ABI mismatch: expected 0x{ExpectedAbi:X8}, got 0x{abi:X8}"); return 1; }
  var config=new Native.EngineConfig { StructSize=(uint)Marshal.SizeOf<Native.EngineConfig>(), AbiVersion=ExpectedAbi, MaxFlows=4096, Flags=0 };
  int status=Native.argos_engine_create(in config,out IntPtr engine);
  if(status!=0 || engine==IntPtr.Zero) { Console.Error.WriteLine($"Native engine creation failed: {status}"); return 1; }
  try { Console.WriteLine($"ARGOS native ABI 0x{abi:X8}: PASS"); }
  finally { Native.argos_engine_destroy(engine); }
  return 0;
 }
}
