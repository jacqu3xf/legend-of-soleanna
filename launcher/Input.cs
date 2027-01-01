// Reads controllers: XInput for Xbox ones, and Windows' older joystick functions for PlayStation ones.
using System;
using System.Diagnostics;
using System.Runtime.InteropServices;

[Flags] enum Press { None = 0, Up = 1, Down = 2, Left = 4, Right = 8, Go = 16, Back = 32 }

class Controllers
{
    [StructLayout(LayoutKind.Sequential)] struct XState { public uint Packet; public ushort Buttons; public byte L, R; public short X, Y, RX, RY; }
    [StructLayout(LayoutKind.Sequential)] struct JoyState { public uint Size, Flags, X, Y, Z, R, U, V, Buttons, ButtonNumber, Pov, Reserved1, Reserved2; }
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct JoyCaps
    {
        public ushort Maker, Product; [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Name;
        public uint XMin, XMax, YMin, YMax, ZMin, ZMax, Buttons, PeriodMin, PeriodMax, RMin, RMax, UMin, UMax, VMin, VMax, Caps, MaxAxes, Axes, MaxButtons;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Key; [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)] public string Driver;
    }
    [DllImport("xinput1_4.dll")] static extern uint XInputGetState(uint index, out XState state);
    [DllImport("winmm.dll")] static extern uint joyGetPosEx(uint id, ref JoyState state);
    [DllImport("winmm.dll", CharSet = CharSet.Unicode, EntryPoint = "joyGetDevCapsW")] static extern uint joyGetDevCaps(UIntPtr id, out JoyCaps caps, uint size);

    const ushort Sony = 0x054C;
    readonly bool[] xbox = new bool[4]; int joystick = -1; bool sony; long looked = -10000; Press before; long repeatAt; readonly Stopwatch clock = Stopwatch.StartNew();
    public bool PlayStation, Used; // What was used last

    // Looking for new controllers is slow, so only do it now and then.
    void Look()
    {
        looked = clock.ElapsedMilliseconds; XState state; var any = false;
        for (uint i = 0; i < 4; i++) any |= xbox[i] = XInputGetState(i, out state) == 0;
        joystick = -1; if (any) return;
        for (uint i = 0; i < 16; i++)
        {
            var info = new JoyState { Size = (uint)Marshal.SizeOf(typeof(JoyState)), Flags = 0xFF }; JoyCaps caps;
            if (joyGetPosEx(i, ref info) != 0 || joyGetDevCaps((UIntPtr)i, out caps, (uint)Marshal.SizeOf(typeof(JoyCaps))) != 0) continue;
            if (joystick < 0 || caps.Maker == Sony) { joystick = (int)i; sony = caps.Maker == Sony; }
        }
    }

    Press Held(bool active)
    {
        if (clock.ElapsedMilliseconds - looked > 2000) Look();
        var held = Press.None;
        for (uint i = 0; i < 4; i++)
        {
            XState state; if (!xbox[i] || XInputGetState(i, out state) != 0) continue; var b = state.Buttons;
            held |= ((b & 1) != 0 || state.Y > 16000 ? Press.Up : 0) | ((b & 2) != 0 || state.Y < -16000 ? Press.Down : 0) | ((b & 4) != 0 || state.X < -16000 ? Press.Left : 0) | ((b & 8) != 0 || state.X > 16000 ? Press.Right : 0)
                | ((b & 0x1010) != 0 ? Press.Go : 0) | ((b & 0x2000) != 0 ? Press.Back : 0);
            if (held != 0 && active) { PlayStation = false; Used = true; }
        }
        if (joystick < 0) return held;

        var joy = new JoyState { Size = (uint)Marshal.SizeOf(typeof(JoyState)), Flags = 0xFF }; if (joyGetPosEx((uint)joystick, ref joy) != 0) return held;
        if (joy.Pov <= 36000) held |= (joy.Pov >= 31500 || joy.Pov <= 4500 ? Press.Up : 0) | (joy.Pov >= 13500 && joy.Pov <= 22500 ? Press.Down : 0) | (joy.Pov >= 22500 && joy.Pov <= 31500 ? Press.Left : 0) | (joy.Pov >= 4500 && joy.Pov <= 13500 ? Press.Right : 0);
        if (sony)
        {
            // Square, cross, circle, triangle, ..., options
            held |= (joy.Y < 16000 ? Press.Up : 0) | (joy.Y > 49500 ? Press.Down : 0) | (joy.X < 16000 ? Press.Left : 0) | (joy.X > 49500 ? Press.Right : 0) | ((joy.Buttons & 0x202) != 0 ? Press.Go : 0) | ((joy.Buttons & 4) != 0 ? Press.Back : 0);
        }
        else held |= ((joy.Buttons & 1) != 0 ? Press.Go : 0) | ((joy.Buttons & 2) != 0 ? Press.Back : 0); // Others may have pedals or throttles as axes
        if (held != 0 && active) { PlayStation = sony; Used = true; }
        return held;
    }

    // What was just pressed. Held directions repeat.
    public Press Read(bool active)
    {
        var held = Held(active); var now = clock.ElapsedMilliseconds; var pressed = held & ~before; const Press directions = Press.Up | Press.Down | Press.Left | Press.Right;
        if (pressed != 0) repeatAt = now + 380; else if ((held & directions) != 0 && now >= repeatAt) { pressed = held & directions; repeatAt = now + 90; }
        before = held; return active ? pressed : Press.None;
    }
}
