using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Web.Script.Serialization;

namespace LensPair
{
    internal static class Profile
    {
        private const string Target = "isa.camera.500dh";
        private static readonly UTF8Encoding Utf8 = new UTF8Encoding(false, true);

        private static object Get(IDictionary<string, object> row, string key)
        {
            object value;
            return row != null && row.TryGetValue(key, out value) ? value : null;
        }

        // Check the settings as numbers. Never convert strings or change a capability.
        private static bool Compatible(IDictionary<string, object> row)
        {
            var video = Get(row, "video_encoding") as IDictionary<string, object>;
            var audio = Get(row, "audio_encoding") as IDictionary<string, object>;
            return object.Equals(Get(row, "miss_version"), 0)
                && object.Equals(Get(row, "full_encrypt"), 0)
                && object.Equals(Get(video, "codec"), 1)
                && object.Equals(Get(audio, "codec"), 4)
                && object.Equals(Get(audio, "sampleRate"), 16000)
                && object.Equals(Get(audio, "sampleSize"), 16)
                && object.Equals(Get(audio, "channelCount"), 1)
                && object.Equals(Get(row, "ptz_direction"), 1)
                && object.Equals(Get(row, "version"), 1);
        }

        private static InvalidDataException InvalidTable()
        {
            return new InvalidDataException("本機型號表格式錯誤，請檢查 IMI Camera 安裝檔。");
        }

        internal static byte[] Prepare(byte[] original)
        {
            if (original == null || original.Length == 0) throw InvalidTable();
            try
            {
                int bom = original.Length >= 3 && original[0] == 0xef &&
                    original[1] == 0xbb && original[2] == 0xbf ? 3 : 0;
                string text = Utf8.GetString(original, bom, original.Length - bom);
                var json = new JavaScriptSerializer();
                var root = json.DeserializeObject(text) as IDictionary<string, object>;
                var rows = Get(root, "devices") as IList;
                if (rows == null) throw InvalidTable();

                int template = -1;
                IDictionary<string, object> existing = null;
                for (int i = 0; i < rows.Count; ++i)
                {
                    var row = rows[i] as IDictionary<string, object>;
                    string model = Get(row, "model") as string;
                    if (string.IsNullOrWhiteSpace(model)) throw InvalidTable();
                    if (model == Target)
                    {
                        if (existing != null)
                            throw new InvalidDataException("型號表有多筆 CW500 雙攝設定，無法判定要使用哪一筆。");
                        existing = row;
                    }
                    else if (template < 0 && (model == "chuangmi.camera.039a01"
                        || model == "chuangmi.camera.049a01" || model == "chuangmi.camera.046b02")
                        && Compatible(row))
                    {
                        template = i;
                    }
                }
                if (existing != null)
                {
                    if (!Compatible(existing))
                        throw new InvalidDataException("本機的 CW500 雙攝設定與已驗證版本不符，已停止套用。");
                    return original;
                }
                if (template < 0)
                    throw new InvalidDataException("本機型號表缺少 CW500 及相容範本，請先更新原廠型號表。");

                // Locate spans in the parsed JSON so unknown fields, other devices and
                // their exact formatting survive, including any original UTF-8 BOM.
                int array = Member(json, text, Skip(text, 0), "devices");
                if (text[array] != '[') throw InvalidTable();
                int pos = array;
                string clone = null;
                for (int i = 0; i < rows.Count; ++i)
                {
                    if (i != 0 && text[pos] != ',') throw InvalidTable();
                    int start = Skip(text, pos + 1);
                    int end = End(text, start);
                    if (i == template)
                    {
                        int model = Member(json, text, start, "model");
                        int after = End(text, model);
                        clone = text.Substring(start, model - start) + json.Serialize(Target)
                            + text.Substring(after, end - after);
                    }
                    pos = Skip(text, end);
                }
                if (text[pos] != ']' || clone == null) throw InvalidTable();
                int offset = original.Length - Utf8.GetByteCount(text.Substring(pos));
                byte[] extra = Utf8.GetBytes("," + clone);
                byte[] result = new byte[original.Length + extra.Length];
                Buffer.BlockCopy(original, 0, result, 0, offset);
                Buffer.BlockCopy(extra, 0, result, offset, extra.Length);
                Buffer.BlockCopy(original, offset, result, offset + extra.Length, original.Length - offset);
                return result;
            }
            catch (ArgumentException) { throw InvalidTable(); }
            catch (InvalidOperationException) { throw InvalidTable(); }
        }

        private static int Skip(string s, int pos)
        {
            while (pos < s.Length && char.IsWhiteSpace(s[pos])) ++pos;
            if (pos >= s.Length) throw InvalidTable();
            return pos;
        }

        // End of a value in already parsed JSON. Ignore punctuation in strings.
        private static int End(string s, int start)
        {
            int depth = 0;
            for (int i = start; i < s.Length; ++i)
            {
                char c = s[i];
                if (c == '"')
                {
                    while (++i < s.Length && s[i] != '"')
                        if (s[i] == '\\') ++i;
                    if (i >= s.Length) throw InvalidTable();
                    if (depth == 0) return i + 1;
                }
                else if (c == '[' || c == '{') ++depth;
                else if (c == ']' || c == '}')
                {
                    if (depth == 0) return i;
                    if (--depth == 0) return i + 1;
                }
                else if (depth == 0 && (c == ',' || char.IsWhiteSpace(c))) return i;
            }
            throw InvalidTable();
        }

        private static int Member(JavaScriptSerializer json, string s, int start, string name)
        {
            if (s[start] != '{') throw InvalidTable();
            int pos = start, found = -1;
            do
            {
                int key = Skip(s, pos + 1);
                if (s[key] != '"') throw InvalidTable();
                int end = End(s, key);
                pos = Skip(s, end);
                if (s[pos] != ':') throw InvalidTable();
                int value = Skip(s, pos + 1);
                if (json.Deserialize<string>(s.Substring(key, end - key)) == name)
                {
                    if (found != -1) throw InvalidTable();
                    found = value;
                }
                pos = Skip(s, End(s, value));
            }
            while (s[pos] == ',');
            if (s[pos] != '}' || found == -1) throw InvalidTable();
            return found;
        }
    }
}
