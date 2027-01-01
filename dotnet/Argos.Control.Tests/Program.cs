using System.IO;

internal static class ArgosControlContractTests
{
    private static int Main()
    {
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
