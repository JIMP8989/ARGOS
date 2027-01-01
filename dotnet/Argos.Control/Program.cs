using System.Diagnostics;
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

    [StructLayout(LayoutKind.Sequential)]
    internal struct EngineStats
    {
        public uint StructSize;
        public uint Reserved;
        public ulong PacketsProcessed;
        public ulong BytesProcessed;
        public ulong PacketsParsed;
        public ulong MalformedPackets;
        public ulong TruncatedPackets;
        public ulong UnsupportedPackets;
        public ulong TcpPackets;
        public ulong UdpPackets;
        public ulong Http1Requests;
        public ulong DnsQuestions;
        public ulong TlsSni;
        public ulong L7Incomplete;
        public ulong L7Errors;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct CaptureStats
    {
        public uint StructSize;
        public uint Flags;
        public ulong PacketsDelivered;
        public ulong BytesDelivered;
        public ulong KernelPackets;
        public ulong KernelDrops;
        public ulong QueueFreezes;
    }

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint argos_abi_version();

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_engine_create(in EngineConfig config, out IntPtr engine);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void argos_engine_destroy(IntPtr engine);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_engine_get_stats(IntPtr engine, ref EngineStats stats);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_capture_start_engine(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string interfaceName,
        in CaptureConfig config,
        IntPtr engine,
        out IntPtr capture);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int argos_capture_get_stats(IntPtr capture, ref CaptureStats stats);

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void argos_capture_stop(IntPtr capture);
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
        int engineSize = Marshal.SizeOf<Native.EngineConfig>();
        int captureConfigSize = Marshal.SizeOf<Native.CaptureConfig>();
        int packetInfoSize = Marshal.SizeOf<Native.PacketInfo>();
        int engineStatsSize = Marshal.SizeOf<Native.EngineStats>();
        int captureStatsSize = Marshal.SizeOf<Native.CaptureStats>();
        if (engineSize != 16 || captureConfigSize != 20 || packetInfoSize != 68 ||
            engineStatsSize != 112 || captureStatsSize != 48)
        {
            Console.Error.WriteLine(
                $"Managed ABI layout mismatch: engine={engineSize}, captureConfig={captureConfigSize}, " +
                $"packetInfo={packetInfoSize}, engineStats={engineStatsSize}, captureStats={captureStatsSize}");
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
            StructSize = (uint)engineSize,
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
            var stats = new Native.EngineStats { StructSize = (uint)engineStatsSize };
            int statsStatus = Native.argos_engine_get_stats(engine, ref stats);
            if (statsStatus != 0)
            {
                Console.Error.WriteLine($"Native engine statistics ABI failed: {statsStatus}");
                return 1;
            }
            Console.WriteLine($"ARGOS native ABI 0x{abi:X8}: PASS");
            Console.WriteLine($"ABI layouts: EngineConfig={engineSize}, CaptureConfig={captureConfigSize}, PacketInfo={packetInfoSize}, EngineStats={engineStatsSize}, CaptureStats={captureStatsSize}");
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


    // Keep informational text off stdout in JSON mode so stdout remains machine-parseable.
    internal static void WriteCaptureBanner(string interfaceName, bool json, TextWriter output)
    {
        if (!json)
            output.WriteLine($"Capturing on {interfaceName}. Press Ctrl+C to stop.");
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

            int startStatus = Native.argos_capture_start_engine(
                interfaceName, in captureConfig, engine, out capture);
            if (startStatus != 0 || capture == IntPtr.Zero)
            {
                Console.Error.WriteLine($"Capture start failed: {StatusText(startStatus)} ({startStatus})");
                return startStatus is 2 or 7 ? 10 : 1;
            }

            WriteCaptureBanner(interfaceName, json, Console.Out);
            ulong previousPackets = 0;
            ulong previousBytes = 0;
            long previousTicks = Stopwatch.GetTimestamp();
            var started = Stopwatch.StartNew();
            while (!cancellation.IsCancellationRequested)
            {
                if (seconds > 0 && started.Elapsed >= TimeSpan.FromSeconds(seconds))
                    break;

                try
                {
                    Task.Delay(TimeSpan.FromSeconds(1), cancellation.Token).GetAwaiter().GetResult();
                }
                catch (OperationCanceledException)
                {
                    break;
                }

                PrintCaptureSnapshot(engine, capture, json, ref previousPackets, ref previousBytes, ref previousTicks);
            }

            PrintCaptureSnapshot(engine, capture, json, ref previousPackets, ref previousBytes, ref previousTicks);
            return 0;
        }
        finally
        {
            if (capture != IntPtr.Zero)
                Native.argos_capture_stop(capture);
            Native.argos_engine_destroy(engine);
            Console.CancelKeyPress -= cancelHandler;
        }
    }

    private static void PrintCaptureSnapshot(
        IntPtr engine, IntPtr capture, bool json,
        ref ulong previousPackets, ref ulong previousBytes, ref long previousTicks)
    {
        var engineStats = new Native.EngineStats
        {
            StructSize = (uint)Marshal.SizeOf<Native.EngineStats>()
        };
        var captureStats = new Native.CaptureStats
        {
            StructSize = (uint)Marshal.SizeOf<Native.CaptureStats>()
        };

        int engineStatus = Native.argos_engine_get_stats(engine, ref engineStats);
        int captureStatus = Native.argos_capture_get_stats(capture, ref captureStats);
        if (engineStatus != 0)
            throw new InvalidOperationException($"Engine statistics failed: {engineStatus}");

        long currentTicks = Stopwatch.GetTimestamp();
        double elapsedSeconds = Math.Max(
            (currentTicks - previousTicks) / (double)Stopwatch.Frequency, 0.000001);
        double packetsPerSecond = (engineStats.PacketsProcessed - previousPackets) / elapsedSeconds;
        double megabitsPerSecond = ((engineStats.BytesProcessed - previousBytes) * 8.0 / 1_000_000.0) / elapsedSeconds;
        previousPackets = engineStats.PacketsProcessed;
        previousBytes = engineStats.BytesProcessed;
        previousTicks = currentTicks;

        var snapshot = new
        {
            timestamp = DateTimeOffset.UtcNow,
            packetsPerSecond,
            megabitsPerSecond,
            packets = engineStats.PacketsProcessed,
            bytes = engineStats.BytesProcessed,
            parsed = engineStats.PacketsParsed,
            malformed = engineStats.MalformedPackets,
            truncated = engineStats.TruncatedPackets,
            unsupported = engineStats.UnsupportedPackets,
            tcp = engineStats.TcpPackets,
            udp = engineStats.UdpPackets,
            http1Requests = engineStats.Http1Requests,
            dnsQuestions = engineStats.DnsQuestions,
            tlsSni = engineStats.TlsSni,
            l7Incomplete = engineStats.L7Incomplete,
            l7Errors = engineStats.L7Errors,
            packetsDelivered = captureStats.PacketsDelivered,
            bytesDelivered = captureStats.BytesDelivered,
            kernelPackets = captureStats.KernelPackets,
            kernelDrops = captureStats.KernelDrops,
            queueFreezes = captureStats.QueueFreezes,
            kernelDropStatsAvailable = captureStatus == 0 &&
                (captureStats.Flags & 1U) == 0
        };

        if (json)
            Console.WriteLine(JsonSerializer.Serialize(snapshot));
        else
            Console.WriteLine(
                $"packets={snapshot.packets:N0} pps={snapshot.packetsPerSecond:N0} Mbps={snapshot.megabitsPerSecond:N2} " +
                $"bytes={snapshot.bytes:N0} parsed={snapshot.parsed:N0} " +
                $"malformed={snapshot.malformed:N0} truncated={snapshot.truncated:N0} unsupported={snapshot.unsupported:N0} " +
                $"tcp={snapshot.tcp:N0} udp={snapshot.udp:N0} http={snapshot.http1Requests:N0} " +
                $"dns={snapshot.dnsQuestions:N0} tlsSni={snapshot.tlsSni:N0} l7Incomplete={snapshot.l7Incomplete:N0} " +
                $"l7Errors={snapshot.l7Errors:N0} kernelDrops=" +
                (snapshot.kernelDropStatsAvailable ? snapshot.kernelDrops.ToString("N0") : "unavailable"));
    }

    private static string StatusText(int status) => status switch
    {
        1 => "Invalid argument or interface",
        2 => "Capture backend unavailable",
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
      Capture and decode L2-L7 metadata. Without --seconds, run until Ctrl+C.

Examples:
  argos-control self-test
  argos-control interfaces
  argos-control capture --interface eth0 --seconds 30
  argos-control capture --interface eth0 --json

Capture requires platform support and sufficient privileges.
The CLI reports packet metadata and the available HTTP/1, DNS-question and TLS ClientHello/SNI parser results for complete protocol units present in individual packets. TCP stream reassembly and parsing across segmented packets are not implemented.
""");
    }
}
