using System;
using System.Runtime.InteropServices;

class Program
{
    [DllImport("labmath", CallingConvention = CallingConvention.Cdecl)]
    private static extern uint rnd();

    [DllImport("labmath", CallingConvention = CallingConvention.Cdecl)]
    private static extern double sum([In] double[] values, int count);

    [DllImport("labmath", CallingConvention = CallingConvention.Cdecl)]
    private static extern float rsqrt(float x);

    [DllImport("labmath", CallingConvention = CallingConvention.Cdecl)]
    private static extern void smooth([In, Out] double[] values, int count, double alpha);

    static void Main()
    {
        double[] values = {10, 20, 10, 30};

        Console.WriteLine($"rnd: {rnd()}");
        Console.WriteLine($"sum: {sum(values, values.Length)}");
        Console.WriteLine($"rsqrt(4): {rsqrt(4)}");
        smooth(values, values.Length, 0.5);
        Console.WriteLine("smooth: " + string.Join(", ", values));
    }
}
