using System.IO;
using System.Runtime.InteropServices;

internal static class ArgosControlContractTests
{
    private static int Main()
    {
        if (Marshal.SizeOf<Native.EngineConfig>() != 16 ||
            Marshal.SizeOf<Native.CaptureConfig>() != 20 ||
            Marshal.SizeOf<Native.EngineStats>() != 112 ||
            Marshal.SizeOf<Native.CaptureStats>() != 48)
        {
            Console.Error.WriteLine("FAIL: managed native ABI struct layout mismatch.");
            return 1;
        }
        Console.WriteLine("PASS: managed native ABI struct layouts.");

        using var jsonOutput = new StringWriter();
        Program.WriteCaptureBanner("eth0", json: true, jsonOutput);
        if (jsonOutput.ToString().Length != 0)
        {
            Console.Error.WriteLine("FAIL: JSON mode wrote a human-readable banner to stdout.");
            return 1;
        }

        using var textOutput = new StringWriter();
        Program.WriteCaptureBanner("eth0", json: false, textOutput);
        if (!textOutput.ToString().Contains("Capturing on eth0.", StringComparison.Ordinal))
        {
            Console.Error.WriteLine("FAIL: text mode did not write its capture banner.");
            return 1;
        }

        Console.WriteLine("PASS: capture banner respects JSON stdout contract.");
        return 0;
    }
}
