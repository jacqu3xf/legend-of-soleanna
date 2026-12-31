// Reads the files on an Xbox 360 disc image (XDVDFS).
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

class Disc : IDisposable
{
    class Entry { public string Path; public long Offset; public long Length; }

    const int Sector = 2048;
    readonly FileStream stream;
    readonly List<Entry> files = new List<Entry>();
    long start = -1;

    public Disc(string path)
    {
        stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read, 1 << 20);
        foreach (var offset in new long[] { 0, 0xFB20, 0x20600, 0x2080000, 0xFD90000 })
            if (offset + 33 * Sector < stream.Length && Encoding.ASCII.GetString(Read(offset + 32 * Sector, 20)) == "MICROSOFT*XBOX*MEDIA") start = offset;
        if (start < 0) { stream.Dispose(); throw new InvalidDataException("This is not an Xbox 360 disc image."); }

        var root = Read(start + 32 * Sector + 20, 8);
        Folder("", BitConverter.ToUInt32(root, 0), BitConverter.ToUInt32(root, 4), 0);
    }

    public bool Contains(string path) { return files.Any(f => string.Equals(f.Path, path, StringComparison.OrdinalIgnoreCase)); }

    byte[] Read(long offset, int length)
    {
        var data = new byte[length]; stream.Position = offset;
        for (int done = 0, count; done < length; done += count) if ((count = stream.Read(data, done, length - done)) == 0) throw new InvalidDataException("The disc image is incomplete.");
        return data;
    }

    void Folder(string parent, uint sector, uint size, int depth)
    {
        if (size == 0) return;
        if (depth > 32 || size > 32 << 20) throw new InvalidDataException("The disc image is damaged.");
        var table = Read(start + (long)sector * Sector, (int)size); var seen = new HashSet<int>(); var next = new Stack<int>(); next.Push(0);
        while (next.Count > 0)
        {
            var at = next.Pop();
            if (!seen.Add(at) || at + 14 > table.Length) continue;
            int left = BitConverter.ToUInt16(table, at), right = BitConverter.ToUInt16(table, at + 2), nameLength = table[at + 13];
            if (left == 0xFFFF || at + 14 + nameLength > table.Length) continue;
            if (left != 0) next.Push(left * 4);
            if (right != 0) next.Push(right * 4);
            var name = Encoding.GetEncoding(28591).GetString(table, at + 14, nameLength);
            if (name == "" || name == "." || name == ".." || name.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0) throw new InvalidDataException("The disc image is damaged.");
            uint first = BitConverter.ToUInt32(table, at + 4), length = BitConverter.ToUInt32(table, at + 8);
            if ((table[at + 12] & 0x10) != 0) { if (parent != "" || name != "$SystemUpdate") Folder(parent + name + "\\", first, length, depth + 1); }
            else files.Add(new Entry { Path = parent + name, Offset = start + (long)first * Sector, Length = length });
        }
    }

    public long Size { get { return files.Sum(f => f.Length); } }

    public void Extract(string folder, Action<double> progress)
    {
        long done = 0, total = Math.Max(1, Size); var buffer = new byte[4 << 20];
        foreach (var file in files.OrderBy(f => f.Offset))
        {
            var target = Path.Combine(folder, file.Path); Directory.CreateDirectory(Path.GetDirectoryName(target));
            using (var output = File.Create(target))
            {
                stream.Position = file.Offset;
                for (long left = file.Length; left > 0;)
                {
                    var count = stream.Read(buffer, 0, (int)Math.Min(left, buffer.Length));
                    if (count == 0) throw new InvalidDataException("The disc image is incomplete.");
                    output.Write(buffer, 0, count); left -= count; done += count; progress((double)done / total);
                }
            }
        }
    }

    public void Dispose() { stream.Dispose(); }
}
