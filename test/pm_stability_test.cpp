// pm_stability_test — nothing that rings may grow, and nothing non-finite may stay (STABILITY.md).
//   - Every ModalBank mode has its poles inside the unit circle, down to thousandths of a hertz.
//   - A non-finite excitation sample costs the bank a block, not the mode.
//   - A ringing mode keeps its level when its pitch moves, by a jump or under vibrato, and a mode
//     dropped from the count stays silent.
//   - The output stage turns NaN and infinity into silence and then recovers; reset empties it, and
//     All Sound Off (CC 120) leaves nothing of the old note in the next one.
//   - A very low note with a long decay (note 0, Pitch -4, T60 20 s) stays finite and dies away.
//   - Ringing walls four octaves below the note die away.
//   - The room's own modes, in their least absorbing room, die away.

#include "FinalModule.hpp"
#include "ModalBank.hpp"
#include "Room.hpp"
#include "VoiceManager.hpp"
#include "pm_addresses.h"
#include "pm_midi.h"
#include "pm_param_data.h"
#include "pm_params.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>

static int g_fails = 0;
#define CHECK(cond, ...)                                                                           \
   do {                                                                                            \
      if (!(cond)) {                                                                               \
         std::printf("FAIL: " __VA_ARGS__);                                                        \
         std::printf("\n");                                                                        \
         ++g_fails;                                                                                \
      }                                                                                            \
   } while (0)

static constexpr double kRates[] = { 44100.0, 48000.0, 96000.0, 192000.0 };

// --- ModalBank ------------------------------------------------------------------------------------

static void testPoles() {
   // The second mode sits seven octaves below the fundamental, under the bank's own 0.1 Hz floor.
   static const ModalMode     modes[] = { { 1.0f, 1.0f, 1.0f }, { 1.0f / 128.0f, 1.0f, 1.0f } };
   static const ModalMaterial two     = { modes, 2, "two" };
   for (const double sr : kRates) {
      ModalBank b;
      b.setSampleRate(sr);
      b.setMaterial(two);
      b.setModeCount(2);
      b.setDampTilt(0.0f);
      long   bad = 0;
      double worst = 0.0, highest = 0.0;
      for (double oct = std::log2(0.1); oct < std::log2(40.0); oct += 0.01)
         for (double t60 = 0.05; t60 < 65.0; t60 *= 1.12) {
            b.setFundamental((float)std::exp2(oct));
            b.setDecayT60((float)t60);
            b.prepare();
            for (int i = 0; i < 2; ++i) {
               const double r = b.modePoleRadius(i);
               worst = std::max(worst, r);
               if (r >= 1.0) {
                  ++bad;
                  highest = std::max(highest, (double)b.modeFrequency(i));
               }
            }
         }
      CHECK(bad == 0, "%.0f Hz: %ld modes on or outside the circle, up to %.2f Hz (worst radius %.7f)",
            sr, bad, highest, worst);
   }
}

static void testBankRecovers() {
   static const ModalMode     modes[] = { { 1.0f, 1.0f, 1.0f } };
   static const ModalMaterial one     = { modes, 1, "one" };
   for (const float bad : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() }) {
      ModalBank b;
      b.setSampleRate(48000.0);
      b.setMaterial(one);
      b.setModeCount(1);
      b.setFundamental(220.0f);
      float in[64] = {}, L[64], R[64];
      in[5] = bad;
      b.processBlock(in, L, R, 64);
      in[5] = 1.0f;
      float peak = 0.0f;
      bool  finite = true;
      for (int k = 0; k < 20; ++k) {
         b.processBlock(k ? nullptr : in, L, R, 64);
         for (const float v : L) {
            finite = finite && std::isfinite(v);
            peak = std::fmax(peak, std::fabs(v));
         }
      }
      CHECK(finite && peak > 0.1f, "the bank rings again after a non-finite sample (peak %g)", peak);
   }
}

// --- retuning a ringing bank ----------------------------------------------------------------------

static const ModalMode     kOneMode[] = { { 1.0f, 1.0f, 1.0f } };
static const ModalMaterial kOne       = { kOneMode, 1, "one" };

// One mode, no decay to speak of, struck by a unit impulse.
static void strikeOne(ModalBank& b, float hz, float t60) {
   b.setSampleRate(48000.0);
   b.setMaterial(kOne);
   b.setModeCount(1);
   b.setFundamental(hz);
   b.setDecayT60(t60);
   b.setDampTilt(0.0f);
   b.setSpread(0.0f);
   float in[1] = { 1.0f }, L[1], R[1];
   b.processBlock(in, L, R, 1);
}

static float ringOn(ModalBank& b, int n) {
   float L[64], R[64], peak = 0.0f;
   for (; n > 0; n -= 64) {
      const int k = std::min(n, 64);
      b.processBlock(nullptr, L, R, k);
      for (int i = 0; i < k; ++i) peak = std::fmax(peak, std::fabs(L[i]));
   }
   return peak;
}

// Each is judged against a bank struck the same way and never retuned, so the decay cancels out.
static void testRetuneJump() {
   for (const float to : { 27.5f, 55.0f, 110.0f, 440.0f, 880.0f }) {
      double least = 1e9, most = 0.0;
      for (int phase = 1; phase <= 220; phase += 3) {   // one period of 220 Hz: every phase of the ring
         ModalBank b, ref;
         strikeOne(b, 220.0f, 10.0f);
         strikeOne(ref, 220.0f, 10.0f);
         ringOn(b, phase);
         ringOn(ref, phase);
         b.setFundamental(to);
         const double ratio = ringOn(b, 4800) / ringOn(ref, 4800);
         least = std::min(least, ratio);
         most  = std::max(most, ratio);
      }
      CHECK(least > 0.98 && most < 1.02, "a jump from 220 to %.1f Hz keeps the level (%.3f to %.3f of it)",
            to, least, most);
   }
}

static void testRetuneVibrato() {
   for (const float hz : { 4.0f, 7.0f, 12.0f, 27.5f, 55.0f, 110.0f, 200.0f })
      for (int rate = 3; rate <= 8; ++rate) {
         ModalBank b, ref;
         strikeOne(b, hz, 60.0f);
         strikeOne(ref, hz, 60.0f);
         constexpr int kStep = 64;
         float peak = 0.0f, want = 0.0f;
         for (int n = 0; n < 480000; n += kStep) {      // 10 s, a tone either way
            b.setFundamental(hz * (float)std::exp2(std::sin(2.0 * M_PI * rate * n / 48000.0) / 6.0));
            const float p = ringOn(b, kStep), q = ringOn(ref, kStep);
            if (n >= 432000) { peak = std::fmax(peak, p); want = std::fmax(want, q); }
         }
         CHECK(std::fabs(peak / want - 1.0f) < 0.03f, "%d Hz vibrato on %.1f Hz: %.3f of the level after 10 s",
               rate, hz, peak / want);
      }
}

// A mode dropped from the count is gone, not waiting to be read at another pitch.
static void testDroppedModes() {
   static const ModalMode     modes[] = { { 1.0f, 1.0f, 1.0f }, { 2.7f, 1.0f, 1.0f } };
   static const ModalMaterial two     = { modes, 2, "two" };
   ModalBank b, ref;
   for (ModalBank* x : { &b, &ref }) {
      x->setMaterial(two);
      x->setSampleRate(48000.0);
      x->setModeCount(2);
      x->setFundamental(440.0f);
      x->setSpread(0.0f);
      float in[64] = { 1.0f }, L[64], R[64];
      x->processBlock(in, L, R, 64);
      x->setModeCount(1);
      ringOn(*x, 64);
   }
   b.setModeCount(2);
   b.setFundamental(55.0f);
   ref.setFundamental(55.0f);
   float L[512], R[512], refL[512], worst = 0.0f, peak = 0.0f;
   b.processBlock(nullptr, L, R, 512);
   ref.processBlock(nullptr, refL, R, 512);
   for (int i = 0; i < 512; ++i) {
      worst = std::fmax(worst, std::fabs(L[i] - refL[i]));
      peak  = std::fmax(peak, std::fabs(refL[i]));
   }
   CHECK(worst < 1e-5f && peak > 0.1f, "a dropped mode stays silent when the count goes up again (off by %g, peak %g)", worst, peak);
}

// --- FinalModule ----------------------------------------------------------------------------------

static const KPBuffPair* passThrough(uint64_t, uint32_t, Module* m) { return &m->output; }

// The output stage, fed by a buffer the test writes.
struct FinalRig {
   static constexpr uint32_t kN = 512;
   Module src{ level1Address, 48000.0, kN, nullptr, nullptr, nullptr, passThrough };
   Module fin{ finalAddress, 48000.0, kN, &finalConstantsGroup, InitFinalModule, DeinitFinalModule,
               ProcessFinalModule, MIDIFinalModule, nullptr, ResetFinalModule, SampleRateFinalModule };
   uint64_t call = 0;
   FinalRig() {
      fin.addParams(&finalConstantsGroup);
      fin.params[FinalOutputParamItemFilterDC - 1] = 1.0f;
      fin.inputs[FinalOutputParamItemInput].buffer   = &src.output;
      fin.inputs[FinalOutputParamItemInput].upstream = &src;
   }
   float* inL() { return src.output.first->data; }
   float* inR() { return src.output.second->data; }
   float* outL() { return fin.output.first->data; }
   float* outR() { return fin.output.second->data; }
   void fill(float v) { std::fill_n(inL(), kN, v); std::fill_n(inR(), kN, v); }
   void sine(int block) {
      for (uint32_t i = 0; i < kN; ++i)
         inL()[i] = inR()[i] = 0.25f * (float)std::sin(2.0 * M_PI * 440.0 * (block * (int)kN + (int)i) / 48000.0);
   }
   void run() { ProcessFinalModule(++call, kN, &fin); }
   bool finite() {
      for (uint32_t i = 0; i < kN; ++i)
         if (!std::isfinite(outL()[i]) || !std::isfinite(outR()[i])) return false;
      return true;
   }
};

static void testFinal() {
   const float inf = std::numeric_limits<float>::infinity();
   const float big = std::numeric_limits<float>::max();
   struct { const char* name; float a, b; } cases[] = {
      { "NaN", std::numeric_limits<float>::quiet_NaN(), 0.0f },
      { "infinity", inf, 0.0f }, { "minus infinity", -inf, 0.0f }, { "both infinities", inf, -inf },
      { "an overflow in the DC blocker", big, -big },
   };
   for (const auto& c : cases) {
      FinalRig hit, clean;
      bool finite = true;
      double worst = 0.0, peak = 0.0;
      for (int k = 0; k < 100; ++k) {
         hit.sine(k);
         clean.sine(k);
         if (k == 1) { hit.inL()[100] = c.a; hit.inL()[101] = c.b; }   // one channel is enough
         hit.run();
         clean.run();
         finite = finite && hit.finite();
         if (k < 90) continue;                  // the DC blocker's restart has settled by then
         for (uint32_t i = 0; i < FinalRig::kN; ++i) {
            worst = std::max(worst, (double)std::fabs(hit.outL()[i] - clean.outL()[i]));
            peak  = std::max(peak, (double)std::fabs(hit.outR()[i]));
         }
      }
      CHECK(finite, "after %s the output stage stays finite", c.name);
      CHECK(worst < 1e-4 && peak > 0.05, "after %s the sound comes back (off by %g, peak %g)", c.name, worst, peak);
   }

   // Reset empties the DC blocker: silence in, exact silence out.
   FinalRig r;
   r.fill(0.5f);
   r.run();
   r.fin.reset();
   r.fill(0.0f);
   r.run();
   float left = 0.0f;
   for (uint32_t i = 0; i < FinalRig::kN; ++i) left = std::fmax(left, std::fabs(r.outL()[i]));
   CHECK(left == 0.0f, "reset empties the output stage (%g left)", left);
}

// --- the whole instrument -------------------------------------------------------------------------

struct Ring {
   double first = 0.0, last = 0.0, badAt = -1.0;   // the first and last second's peaks
   bool dies() const { return badAt < 0.0 && first > 1e-4 && last < 0.5 * first; }
};

template <class Render> static Ring listen(double sr, double seconds, Render render) {
   constexpr int kN = 256;
   float L[kN], R[kN];
   Ring  g;
   for (long k = 0; k * kN < (long)(sr * seconds); ++k) {
      std::fill_n(L, kN, 0.0f);
      std::fill_n(R, kN, 0.0f);
      render(L, R, kN);
      const double t = k * kN / sr;
      for (int i = 0; i < kN; ++i) {
         if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { g.badAt = t; return g; }
         const double a = std::max(std::fabs(L[i]), std::fabs(R[i]));
         if (t < 1.0) g.first = std::max(g.first, a);
         if (t > seconds - 1.0) g.last = std::max(g.last, a);
      }
   }
   return g;
}

static std::unique_ptr<VoiceManager> makeVoices(double sr) {
   auto vm = std::make_unique<VoiceManager>(sr, 512);
   auto set = [&](MIDIParamItem item, float v) {
      vm->setVoiceManagerParameter(MODULE_PARAM_ADDRESS(ModuleParamKindMIDI, ModuleInstance1, item), v);
   };
   set(MIDIParamItemVoiceCount, 8);
   set(MIDIParamItemChannelFilterValue, 0);
   set(MIDIParamItemGroupFilterValue, 0);
   set(MIDIParamItemVoiceStealAlgorithm, 0);
   set(MIDIParamItemFreeRun, 0);
   set(MIDIParamItemLegato, 0);
   return vm;
}

static Ring play(VoiceManager& vm, int note, double sr, double seconds) {
   vm.handleMIDIMessage(pm::makeNoteOn((uint8_t)note, 0xFFFF));
   return listen(sr, seconds, [&](float* L, float* R, int n) { vm.process((uint32_t)n, L, R); });
}

#define REPORT(g, ...)                                                                             \
   do {                                                                                            \
      char what[160];                                                                              \
      std::snprintf(what, sizeof what, __VA_ARGS__);                                               \
      CHECK((g).dies(), "%s: first second %.3g, last %.3g, non-finite at %.2f s", what,            \
            (g).first, (g).last, (g).badAt);                                                       \
   } while (0)

static void setBank(VoiceManager& vm, ModalBankParamItem item, float v) {
   vm.setParameter(MODULE_PARAM_FROM_BASE_AND_ITEM(modalBank1Address, item), v);
}

static void testLongRing() {
   for (const double sr : { 48000.0, 192000.0 }) {
      auto vm = makeVoices(sr);
      setBank(*vm, ModalBankParamItemPitch, -4.0f);
      setBank(*vm, ModalBankParamItemDecayT60, 20.0f);
      setBank(*vm, ModalBankParamItemMaterial, 0.0f);
      const Ring g = play(*vm, 0, sr, sr > 1e5 ? 6.0 : 12.0);
      REPORT(g, "note 0, Pitch -4, T60 20 s at %.0f Hz", sr);
   }
}

static void testWalls() {
   auto setRoom = [](VoiceManager& vm, RoomParamItem item, float v) {
      vm.setParameter(MODULE_PARAM_ADDRESS(ModuleParamKindRoom, ModuleInstance1, item), v);
   };
   for (int note = 28; note <= 41; ++note) {
      auto vm = makeVoices(192000.0);
      setRoom(*vm, RoomParamItemSideRing, 2.0f);
      setRoom(*vm, RoomParamItemSideRingRatio, 1.0f / 16.0f);
      setRoom(*vm, RoomParamItemSideRingT60, 20.0f);
      setRoom(*vm, RoomParamItemSideRingMat, 7.0f);
      setBank(*vm, ModalBankParamItemDecayT60, 2.0f);
      const Ring g = play(*vm, note, 192000.0, 6.0);
      REPORT(g, "ringing side walls at 1/16, T60 20 s, note %d at 192 kHz", note);
   }
}

static void testRoomModes() {
   for (const double sr : { 48000.0, 192000.0 })
      for (const float f0 : { 21.0f, 55.0f, 220.0f }) {
         auto room = std::make_unique<Room>();
         room->setSampleRate(sr);
         Room::Settings s;
         s.airT60 = 12.0f;
         s.wall[0].absorb = s.wall[1].absorb = 0.0f;
         room->setSettings(s);
         room->strike(f0);
         bool first = true;
         const Ring g = listen(sr, 8.0, [&](float* L, float* R, int n) {
            float in[256] = {};
            if (first) in[0] = 1.0f;
            first = false;
            room->processBlock(in, L, R, n);
         });
         REPORT(g, "room without absorption, %.0f Hz fundamental at %.0f Hz", f0, sr);
      }
}

// The same through the instrument: a held note moved two octaves down, or up, by the Pitch knob.
static void testRetuneInstrument() {
   auto peakAfter = [](float pitch) {
      auto vm = makeVoices(48000.0);
      setBank(*vm, ModalBankParamItemMaterial, float(ModalBankMaterialGen0));
      // The object alone, through the room's direct path.
      for (const RoomParamItem item : { RoomParamItemEarly, RoomParamItemLate, RoomParamItemMicWidth })
         vm->setParameter(MODULE_PARAM_ADDRESS(ModuleParamKindRoom, ModuleInstance1, item), 0.0f);
      setBank(*vm, ModalBankParamItemModeCount, 1.0f);
      setBank(*vm, ModalBankParamItemDecayT60, 20.0f);
      vm->handleMIDIMessage(pm::makeNoteOn(69, 0x4000));   // soft, clear of the output limiter
      float L[256], R[256], peak = 0.0f;
      for (int k = 0; k < 300; ++k) {
         if (k == 150) setBank(*vm, ModalBankParamItemPitch, pitch);
         std::fill_n(L, 256, 0.0f);
         std::fill_n(R, 256, 0.0f);
         vm->process(256, L, R);
         if (k >= 170)
            for (const float v : L) peak = std::fmax(peak, std::fabs(v));
      }
      return peak;
   };
   const float still = peakAfter(0.0f);
   CHECK(still > 1e-3f, "the held note sounds (%g)", still);
   for (const float pitch : { -2.0f, -1.0f, 1.0f, 2.0f }) {
      const float ratio = peakAfter(pitch) / still;
      CHECK(std::fabs(ratio - 1.0f) < 0.05f, "Pitch moved %+.0f octaves on a held note: %.3f of the level", pitch, ratio);
   }
}

// All Sound Off (CC 120) in the middle of a loud low note, then a very soft high one: it must sound as
// it does on a fresh instrument. Stopped at several moments, since what could be left depends on
// where the low note's wave was.
static void testSoundOff() {
   auto softNote = [](int blocksOfLowNote) {
      auto vm = makeVoices(48000.0);
      vm->setVoiceManagerParameter(MODULE_PARAM_ADDRESS(ModuleParamKindMIDI, ModuleInstance1, MIDIParamItemVoiceCount), 1);
      vm->setParameter(slew1RiseAddress, 1e-8f);   // no glide, as the plugin sets it in poly
      vm->setParameter(slew1FallAddress, 1e-8f);
      float L[64], R[64], peak = 0.0f;
      auto run = [&](int blocks) {
         peak = 0.0f;
         for (int k = 0; k < blocks; ++k) {
            std::fill_n(L, 64, 0.0f);
            std::fill_n(R, 64, 0.0f);
            vm->process(64, L, R);
            for (int i = 0; i < 64; ++i) peak = std::fmax(peak, std::fmax(std::fabs(L[i]), std::fabs(R[i])));
         }
         return peak;
      };
      if (blocksOfLowNote) {
         vm->handleMIDIMessage(pm::makeNoteOn(36, 0xFFFF));
         run(blocksOfLowNote);
         vm->handleMIDIMessage(pm::fromMidi1Bytes(0xB0, 120, 0));
         run(5);   // past its 5 ms fade
      }
      vm->handleMIDIMessage(pm::makeNoteOn(84, 0x0400));
      return run(150);
   };
   const float fresh = softNote(0);
   float worst = 0.0f;
   for (int blocks = 40; blocks < 60; ++blocks) worst = std::fmax(worst, softNote(blocks));
   CHECK(fresh > 1e-5f && worst < 1.1f * fresh,
         "a soft note after All Sound Off peaks at %.4f, on a fresh instrument at %.4f", worst, fresh);
}

int main() {
   testPoles();
   testBankRecovers();
   testRetuneJump();
   testRetuneVibrato();
   testDroppedModes();
   testFinal();
   testLongRing();
   testRetuneInstrument();
   testSoundOff();
   testWalls();
   testRoomModes();

   if (g_fails) {
      std::printf("%d FAILED\n", g_fails);
      return 1;
   }
   std::printf("ALL PASS\n");
   return 0;
}
