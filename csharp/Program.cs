using System.Text;

namespace CampusVending;

internal static class Program
{
    private static void Main()
    {
        Console.InputEncoding = Encoding.UTF8;
        Console.OutputEncoding = Encoding.UTF8;
        new RuntimeApplication().Run();
    }
}
