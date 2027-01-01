using System.Net.NetworkInformation;
using System.Runtime.InteropServices;
using System.Text.Json;

internal static class Native
{
    private const string Library = "argos_engine";

    [StructLayout(LayoutKind.Sequential)]
    internal struct EngineConfig
    {
        public uint StructSize;
        public uint AbiVersion;
        public uint MaxFlows;
        public uint Flags;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct CaptureConfig
    {
        public uint StructSize;
        public uint BlockSize;
        public uint BlockCount;
        public uint FrameSize;
        public uint RetireTimeoutMs;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal unsafe struct PacketInfo
    {
        public uint StructSize;
        public uint Flags;
        public uint CapturedLength;
        public uint WireLength;
        public uint PayloadOffset;
        public uint PayloadLength;
        public ushort EtherType;
        public ushort SourcePort;
        public ushort DestinationPort;
        public byte IpVersion;
        public byte TransportProtocol;
        public byte VlanCount;
        public byte Reserved;
        public fixed byte SourceAddress[16];
        public fixed byte DestinationAddress[16];
    }

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    internal delegate void PacketCallback(
        IntPtr packet, uint capturedLength, uint wireLength, ulong timestampNs, IntPtr userData);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint argos_abi_version();

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_engine_create(in EngineConfig config, out IntPtr engine);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void argos_engine_destroy(IntPtr engine);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_engine_process_packet(
        IntPtr engine, IntPtr packet, uint capturedLength, uint wireLength, ref PacketInfo info);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_capture_start(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string interfaceName,
        in CaptureConfig config,
        PacketCallback callback,
        IntPtr userData,
        out IntPtr capture);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void argos_capture_stop(IntPtr capture);
}

internal sealed class CaptureContext
{
    public required IntPtr Engine { get; init; }
    public long Packets;
    public long Bytes;
    public long Parsed;
    public long Malformed;
    public long Truncated;
    public long Tcp;
    public long Udp;
}

internal static class Program
{
    private const uint ExpectedAbi = 0x00020000;

    private static int Main(string[] args)
    {
        try
        {
            if (args.Length == 0 || args[0] is "help" or "--help" or "-h")
            {
                PrintHelp();
                return 0;
            }

            return args[0] switch
            {
                "self-test" => SelfTest(),
                "doctor" => Doctor(),
                "interfaces" => ListInterfaces(),
                "capture" => Capture(args[1..]),
                _ => UnknownCommand(args[0])
            };
        }
        catch (DllNotFoundException ex)
        {
            Console.Error.WriteLine($"Native library unavailable: {ex.Message}");
            return 10;
        }
        catch (EntryPointNotFoundException ex)
        {
            Console.Error.WriteLine($"Native ABI entry point unavailable: {ex.Message}");
            return 11;
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"Fatal error: {ex.Message}");
            return 1;
        }
    }

    private static int SelfTest()
    {
        if (Marshal.SizeOf<Native.EngineConfig>() != 16 ||
            Marshal.SizeOf<Native.CaptureConfig>() != 20 ||
            Marshal.SizeOf<Native.PacketInfo>() != 68)
        {
            Console.Error.WriteLine(
                $"Managed ABI layout mismatch: engine={Marshal.SizeOf<Native.EngineConfig>()}, " +
                $"capture={Marshal.SizeOf<Native.CaptureConfig>()}, packet={Marshal.SizeOf<Native.PacketInfo>()}");
            return 1;
        }

        uint abi = Native.argos_abi_version();
        if (abi != ExpectedAbi)
        {
            Console.Error.WriteLine($"ABI mismatch: expected 0x{ExpectedAbi:X8}, got 0x{abi:X8}");
            return 1;
        }

        var config = new Native.EngineConfig
        {
            StructSize = (uint)Marshal.SizeOf<Native.EngineConfig>(),
            AbiVersion = ExpectedAbi,
            MaxFlows = 4096,
            Flags = 0
        };

        int status = Native.argos_engine_create(in config, out IntPtr engine);
        if (status != 0 || engine == IntPtr.Zero)
        {
            Console.Error.WriteLine($"Native engine creation failed: {status}");
            return 1;
        }

        try
        {
            Console.WriteLine($"ARGOS native ABI 0x{abi:X8}: PASS");
            return 0;
        }
        finally
        {
            Native.argos_engine_destroy(engine);
        }
    }

    private static int Doctor()
    {
        Console.WriteLine($"ARGOS control plane — .NET {Environment.Version}");
        Console.WriteLine($"OS: {RuntimeInformation.OSDescription}");
        Console.WriteLine($"Architecture: {RuntimeInformation.ProcessArchitecture}");
        Console.WriteLine($"ABI expected: 0x{ExpectedAbi:X8}");
        try
        {
            Console.WriteLine($"ABI loaded: 0x{Native.argos_abi_version():X8}");
            return 0;
        }
        catch (Exception ex) when (ex is DllNotFoundException or EntryPointNotFoundException)
        {
            Console.Error.WriteLine($"Native engine not loadable: {ex.Message}");
            return 10;
        }
    }

    private static int ListInterfaces()
    {
        foreach (NetworkInterface item in NetworkInterface.GetAllNetworkInterfaces()
                     .OrderBy(x => x.Name, StringComparer.OrdinalIgnoreCase))
        {
            Console.WriteLine($"{item.Name}\t{item.Id}\t{item.NetworkInterfaceType}\t{item.OperationalStatus}");
        }
        return 0;
    }

    private static int Capture(string[] args)
    {
        string? interfaceName = null;
        int seconds = 0;
        bool json = false;

        for (int i = 0; i < args.Length; i++)
        {
            switch (args[i])
            {
                case "--interface" when i + 1 < args.Length:
                    interfaceName = args[++i];
                    break;
                case "--seconds" when i + 1 < args.Length &&
                                      int.TryParse(args[i + 1], out int parsedSeconds) &&
                                      parsedSeconds > 0:
                    seconds = parsedSeconds;
                    i++;
                    break;
                case "--json":
                    json = true;
                    break;
                default:
                    Console.Error.WriteLine($"Unknown or incomplete capture argument: {args[i]}");
                    return 2;
            }
        }

        if (string.IsNullOrWhiteSpace(interfaceName))
        {
            Console.Error.WriteLine("capture requires --interface <name-or-adapter-id>");
            return 2;
        }

        uint abi = Native.argos_abi_version();
        if (abi != ExpectedAbi)
        {
            Console.Error.WriteLine($"ABI mismatch: expected 0x{ExpectedAbi:X8}, got 0x{abi:X8}");
            return 1;
        }

        var engineConfig = new Native.EngineConfig
        {
            StructSize = (uint)Marshal.SizeOf<Native.EngineConfig>(),
            AbiVersion = ExpectedAbi,
            MaxFlows = 65536,
            Flags = 0
        };
        int createStatus = Native.argos_engine_create(in engineConfig, out IntPtr engine);
        if (createStatus != 0 || engine == IntPtr.Zero)
        {
            Console.Error.WriteLine($"Engine initialization failed: {createStatus}");
            return 1;
        }

        using var cancellation = new CancellationTokenSource();
        ConsoleCancelEventHandler cancelHandler = (_, eventArgs) =>
        {
            eventArgs.Cancel = true;
            cancellation.Cancel();
        };
        Console.CancelKeyPress += cancelHandler;

        var context = new CaptureContext { Engine = engine };
        GCHandle contextHandle = GCHandle.Alloc(context);
        Native.PacketCallback callback = OnPacket;
        IntPtr capture = IntPtr.Zero;

        try
        {
            var captureConfig = new Native.CaptureConfig
            {
                StructSize = (uint)Marshal.SizeOf<Native.CaptureConfig>(),
                BlockSize = 1U * 1024U * 1024U,
                BlockCount = 4,
                FrameSize = 4096,
                RetireTimeoutMs = 64
            };

            int startStatus = Native.argos_capture_start(
                interfaceName, in captureConfig, callback, GCHandle.ToIntPtr(contextHandle), out capture);
            if (startStatus != 0 || capture == IntPtr.Zero)
            {
                Console.Error.WriteLine($"Capture start failed: {StatusText(startStatus)} ({startStatus})");
                return startStatus is 2 or 7 ? 10 : 1;
            }

            Console.WriteLine($"Capturing on {interfaceName}. Press Ctrl+C to stop.");
            var started = DateTimeOffset.UtcNow;
            while (!cancellation.IsCancellationRequested)
            {
                if (seconds > 0 && DateTimeOffset.UtcNow - started >= TimeSpan.FromSeconds(seconds))
                    break;

                try
                {
                    awaitDelay(cancellation.Token).GetAwaiter().GetResult();
                }
                catch (OperationCanceledException)
                {
                    break;
                }

                var snapshot = new
                {
                    timestamp = DateTimeOffset.UtcNow,
                    packets = Interlocked.Read(ref context.Packets),
                    bytes = Interlocked.Read(ref context.Bytes),
                    parsed = Interlocked.Read(ref context.Parsed),
                    malformed = Interlocked.Read(ref context.Malformed),
                    truncated = Interlocked.Read(ref context.Truncated),
                    tcp = Interlocked.Read(ref context.Tcp),
                    udp = Interlocked.Read(ref context.Udp)
                };

                if (json)
                    Console.WriteLine(JsonSerializer.Serialize(snapshot));
                else
                    Console.WriteLine($"packets={snapshot.packets:N0} bytes={snapshot.bytes:N0} parsed={snapshot.parsed:N0} malformed={snapshot.malformed:N0} truncated={snapshot.truncated:N0} tcp={snapshot.tcp:N0} udp={snapshot.udp:N0}");
            }

            return 0;
        }
        finally
        {
            if (capture != IntPtr.Zero)
                Native.argos_capture_stop(capture);
            if (contextHandle.IsAllocated)
                contextHandle.Free();
            Native.argos_engine_destroy(engine);
            Console.CancelKeyPress -= cancelHandler;
        }
    }

    private static Task awaitDelay(CancellationToken token) =>
        Task.Delay(TimeSpan.FromSeconds(1), token);

    private static void OnPacket(
        IntPtr packet, uint capturedLength, uint wireLength, ulong timestampNs, IntPtr userData)
    {
        _ = timestampNs;
        try
        {
            var handle = GCHandle.FromIntPtr(userData);
            if (handle.Target is not CaptureContext context)
                return;

            var info = new Native.PacketInfo
            {
                StructSize = (uint)Marshal.SizeOf<Native.PacketInfo>()
            };
            int status = Native.argos_engine_process_packet(
                context.Engine, packet, capturedLength, wireLength, ref info);

            Interlocked.Increment(ref context.Packets);
            Interlocked.Add(ref context.Bytes, capturedLength);
            if (status == 0)
            {
                Interlocked.Increment(ref context.Parsed);
                if (info.TransportProtocol == 6) Interlocked.Increment(ref context.Tcp);
                if (info.TransportProtocol == 17) Interlocked.Increment(ref context.Udp);
            }
            else if (status == 4)
            {
                Interlocked.Increment(ref context.Malformed);
            }
            else if (status == 5)
            {
                Interlocked.Increment(ref context.Truncated);
            }
        }
        catch
        {
            // Never allow a managed exception to unwind through a native callback frame.
        }
    }

    private static string StatusText(int status) => status switch
    {
        1 => "Invalid argument or interface",
        2 => "Capture backend unavailable or permission denied",
        3 => "Native internal error",
        7 => "Insufficient privileges for packet capture",
        _ => "Unknown capture error"
    };

    private static int UnknownCommand(string command)
    {
        Console.Error.WriteLine($"Unknown command: {command}");
        PrintHelp();
        return 2;
    }

    private static void PrintHelp()
    {
        Console.WriteLine("""
ARGOS — Advanced Reassembly Guardian Of Streams

Commands:
  self-test
      Validate the versioned C ABI and native engine lifecycle.
  doctor
      Display runtime details and verify native library loading.
  interfaces
      List operating-system network interfaces.
  capture --interface <name-or-adapter-id> [--seconds N] [--json]
      Capture and decode L2-L4 packets. Without --seconds, run until Ctrl+C.

Examples:
  argos-control self-test
  argos-control interfaces
  argos-control capture --interface eth0 --seconds 30
  argos-control capture --interface eth0 --json

Capture requires platform support and sufficient privileges.
The current CLI reports L2-L4 metadata only; TCP reassembly and L7 integration are pending.
""");
    }
}
