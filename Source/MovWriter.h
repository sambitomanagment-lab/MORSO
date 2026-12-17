#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <vector>

// Scrive un .mov (video JPEG + audio PCM 16 bit) senza librerie esterne.
class MovWriter
{
public:
    MovWriter (const juce::File& f, int width, int height, int framesPerSecond, int sampleRate)
        : out (f), w (width), h (height), fps (framesPerSecond), sr (sampleRate)
    {
        if (! ok()) return;
        out.setPosition (0); out.truncate();
        Atom ft; ft.tag ("qt  "); ft.u32 (0x200); ft.tag ("qt  "); put ("ftyp", ft.d);
        mdat = out.getPosition(); out.writeIntBigEndian (1); out.write ("mdat", 4); out.writeInt64BigEndian (0);
    }
    bool ok() const { return out.openedOk() && good; }

    static juce::MemoryBlock encode (const juce::Image& img)   // si puo' chiamare da piu' thread insieme
    {
        juce::MemoryOutputStream m; juce::JPEGImageFormat j; j.setQuality (.95f); j.writeImageToStream (img, m);
        return m.getMemoryBlock();
    }

    void add (const juce::Image& img, const juce::AudioBuffer<float>& a, int start, int n) { addEncoded (encode (img), a, start, n); }

    void addEncoded (const juce::MemoryBlock& jpeg, const juce::AudioBuffer<float>& a, int start, int n)
    {
        vOff.push_back (out.getPosition()); vSize.push_back ((juce::uint32) jpeg.getSize());
        good = good && out.write (jpeg.getData(), jpeg.getSize());
        pcm.clear();
        for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c)
        {
            const float v = start + i < a.getNumSamples() ? a.getSample (std::min (c, a.getNumChannels() - 1), start + i) : 0.f;
            pcm.push_back ((juce::int16) juce::ByteOrder::swapIfBigEndian ((juce::uint16) juce::roundToInt (juce::jlimit (-1.f, 1.f, v) * 32767.f)));
        }
        aOff.push_back (out.getPosition()); aN.push_back ((juce::uint32) n); total += (juce::uint32) n;
        good = good && out.write (pcm.data(), pcm.size() * 2);
    }

    bool finish()
    {
        const auto end = out.getPosition();
        const auto vd = (juce::uint32) vOff.size() * 1000u, ms = (juce::uint32) ((juce::uint64) vOff.size() * 1000u / (juce::uint32) fps);
        const auto ams = (juce::uint32) ((juce::uint64) total * 1000u / (juce::uint32) sr);
        Atom mv; mv.u32 (0); mv.u32 (0); mv.u32 (0); mv.u32 (1000); mv.u32 (std::max (ms, ams)); mv.u32 (0x10000); mv.u16 (0x100); mv.zero (10); mv.matrix(); mv.zero (24); mv.u32 (3);
        Atom moov; moov.atom ("mvhd", mv);

        Atom vs; vs.u32 (0); vs.u32 (1);
        { Atom e; e.zero (6); e.u16 (1); e.zero (4); e.tag ("appl"); e.u32 (0); e.u32 (0x300); e.u16 ((juce::uint16) w); e.u16 ((juce::uint16) h);
          e.u32 (0x480000); e.u32 (0x480000); e.u32 (0); e.u16 (1); e.zero (32); e.u16 (24); e.u16 (0xffff); vs.atom ("jpeg", e); }
        Atom vtt; vtt.u32 (0); vtt.u32 (1); vtt.u32 ((juce::uint32) vOff.size()); vtt.u32 (1000);
        Atom vsc; vsc.u32 (0); vsc.u32 (1); vsc.u32 (1); vsc.u32 (1); vsc.u32 (1);
        Atom vsz; vsz.u32 (0); vsz.u32 (0); vsz.u32 ((juce::uint32) vSize.size()); for (auto s : vSize) vsz.u32 (s);
        moov.atom ("trak", track (true, 1, ms, (juce::uint32) fps * 1000u, vd, vs, vtt, vsc, vsz, vOff));

        Atom as; as.u32 (0); as.u32 (1);
        { Atom e; e.zero (6); e.u16 (1); e.zero (8); e.u16 (2); e.u16 (16); e.zero (4); e.u32 (std::min ((juce::uint32) sr, 65535u) << 16); as.atom ("sowt", e); }
        Atom att; att.u32 (0); att.u32 (1); att.u32 (total); att.u32 (1);
        Atom asc, runs; juce::uint32 nr = 0; for (size_t i = 0; i < aN.size(); ++i) if (i == 0 || aN[i] != aN[i - 1]) { runs.u32 ((juce::uint32) i + 1); runs.u32 (aN[i]); runs.u32 (1); ++nr; }
        asc.u32 (0); asc.u32 (nr); asc.d.write (runs.d.getData(), runs.d.getDataSize());
        Atom asz; asz.u32 (0); asz.u32 (1); asz.u32 (total);
        moov.atom ("trak", track (false, 2, ams, (juce::uint32) sr, total, as, att, asc, asz, aOff));
        put ("moov", moov.d);

        out.setPosition (mdat + 8); out.writeInt64BigEndian (end - mdat); out.flush();
        return ok();
    }

private:
    struct Atom
    {
        juce::MemoryOutputStream d;
        Atom() = default;
        Atom (const Atom& o) { d.write (o.d.getData(), o.d.getDataSize()); }
        void u32 (juce::uint32 v) { d.writeIntBigEndian ((int) v); }
        void u16 (juce::uint16 v) { d.writeShortBigEndian ((short) v); }
        void zero (int n) { d.writeRepeatedByte (0, (size_t) n); }
        void tag (const char* t) { d.write (t, 4); }
        void atom (const char* t, const Atom& a) { u32 ((juce::uint32) a.d.getDataSize() + 8); tag (t); d.write (a.d.getData(), a.d.getDataSize()); }
        void matrix() { for (juce::uint32 v : { 0x10000u, 0u, 0u, 0u, 0x10000u, 0u, 0u, 0u, 0x40000000u }) u32 (v); }
    };
    void put (const char* t, const juce::MemoryOutputStream& m) { out.writeIntBigEndian ((int) m.getDataSize() + 8); out.write (t, 4); good = out.write (m.getData(), m.getDataSize()) && good; }

    Atom track (bool video, juce::uint32 id, juce::uint32 ms, juce::uint32 scale, juce::uint32 dur, const Atom& sd, const Atom& tt, const Atom& sc, const Atom& sz, const std::vector<juce::int64>& off)
    {
        Atom tk; tk.u32 (15); tk.u32 (0); tk.u32 (0); tk.u32 (id); tk.u32 (0); tk.u32 (ms); tk.zero (8); tk.u16 (0); tk.u16 (0); tk.u16 (video ? 0 : 0x100); tk.u16 (0); tk.matrix();
        tk.u32 (video ? (juce::uint32) w << 16 : 0); tk.u32 (video ? (juce::uint32) h << 16 : 0);
        Atom md; md.u32 (0); md.u32 (0); md.u32 (0); md.u32 (scale); md.u32 (dur); md.u16 (0x7fff); md.u16 (0);
        auto hd = [] (const char* a, const char* b) { Atom x; x.u32 (0); x.tag (a); x.tag (b); x.zero (12); x.zero (1); return x; };
        Atom st; st.atom ("stsd", sd); st.atom ("stts", tt); st.atom ("stsc", sc); st.atom ("stsz", sz);
        Atom co; co.u32 (0); co.u32 ((juce::uint32) off.size()); for (auto o : off) co.d.writeInt64BigEndian (o); st.atom ("co64", co);
        Atom url; url.u32 (1); Atom dr; dr.u32 (0); dr.u32 (1); dr.atom ("alis", url); Atom di; di.atom ("dref", dr);
        Atom mi; if (video) { Atom v; v.u32 (1); v.u16 (0x40); v.zero (6); mi.atom ("vmhd", v); } else { Atom s; s.zero (8); mi.atom ("smhd", s); }
        mi.atom ("hdlr", hd ("dhlr", "alis")); mi.atom ("dinf", di); mi.atom ("stbl", st);
        Atom m; m.atom ("mdhd", md); m.atom ("hdlr", hd ("mhlr", video ? "vide" : "soun")); m.atom ("minf", mi);
        Atom t; t.atom ("tkhd", tk); t.atom ("mdia", m); return t;
    }

    juce::FileOutputStream out; int w, h, fps, sr; juce::int64 mdat = 0; bool good = true;
    std::vector<juce::int64> vOff, aOff; std::vector<juce::uint32> vSize, aN; std::vector<juce::int16> pcm; juce::uint32 total = 0;
};
