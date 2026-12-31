// test/pm_steal_test.cpp: taking a voice from a sounding note when none is free (voice stealing).
//   1. the old note fades for 5 ms and the new one starts on the next sample, however the block is split
//   2. the new note sounds as it would on a free voice
//   3. a key let go while its note waits: the note is as short as it was played, and ends
//   4. when nothing else can be stolen, the newest note takes the waiting note's place
//   5. a reset, all notes off and the sustain pedal all reach the waiting note
// Prints "ALL PASS" on success.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "VoiceManager.hpp"
#include "pm_addresses.h"
#include "pm_midi.h"
#include "pm_params.h"

static int g_fails = 0;
static void check(bool ok, const std::string& what) {
   std::printf("%s: %s\n", ok ? "ok" : "FAIL", what.c_str());
   if (!ok) ++g_fails;
}

static constexpr double kRate = 48000.0;
static constexpr int kFade = 240;   // 5 ms
static constexpr int kOld = 48, kNew = 55, kThird = 60;

// No envelope modes here: the note rings down by itself.
static constexpr int kEnvelopeModes = 1;
static void setEnvelopeMode(VoiceManager&, int) {}

struct Instrument {
   VoiceManager vm;
   std::vector<float> out;   // left then right, everything played so far
   explicit Instrument(int voices = 1, int envelopeMode = 0) : vm(kRate, 512) {
      set(MIDIParamItemChannelFilterValue, 0);
      set(MIDIParamItemGroupFilterValue, 0);
      set(MIDIParamItemVoiceStealAlgorithm, 0);
      set(MIDIParamItemVoiceCount, float(voices));
      setEnvelopeMode(vm, envelopeMode);
      // No glide, as the plugin has it in poly.
      for (const int item : { int(SlewParamItemRise), int(SlewParamItemFall) })
         vm.setParameter(MODULE_PARAM_FROM_BASE_AND_ITEM(slew1Address, item), 1e-8f);
      play(kFade);
   }
   void set(MIDIParamItem item, float v) {
      vm.setVoiceManagerParameter(MODULE_PARAM_ADDRESS(ModuleParamKindMIDI, ModuleInstance1, item), v);
   }
   void midi(int status, int a, int b) { vm.handleMIDIMessage(pm::fromMidi1Bytes(uint8_t(status), uint8_t(a), uint8_t(b))); }
   void on(int key) { midi(0x90, key, 100); }
   void off(int key) { midi(0x80, key, 0); }
   void play(int frames, int chunk = kFade) {
      while (frames > 0) {
         const int n = std::min(frames, chunk);
         float L[512] = {}, R[512] = {};
         vm.process(uint32_t(n), L, R);
         for (int i = 0; i < n; ++i) { out.push_back(L[i]); out.push_back(R[i]); }
         frames -= n;
      }
   }
   int now() const { return int(out.size() / 2); }
   float level(int from, int to) const {
      float p = 0.0f;
      for (int i = 2 * from; i < 2 * to; ++i) p = std::fmax(p, std::fabs(out[size_t(i)]));
      return p;
   }
   bool holds(int key) { return vm.holdsNote(pm::fromMidi1Bytes(0x90, uint8_t(key), 100)); }
};

// Make `in` a free, silent voice whose last note was kOld: the pitch still slides from there, for a few
// samples even with no glide, so a stolen voice's twin needs the same past.
static void useOnce(Instrument& in) {
   in.on(kOld);
   in.play(9600);
   in.midi(0xB0, 120, 0);
   in.play(kFade);
}

// The largest difference between a's output from `at` and b's from `bt`.
static float difference(const Instrument& a, int at, const Instrument& b, int bt, int frames) {
   float d = 0.0f;
   for (int i = 0; i < 2 * frames; ++i) d = std::fmax(d, std::fabs(a.out[size_t(2 * at + i)] - b.out[size_t(2 * bt + i)]));
   return d;
}

static void testStart() {
   // Struck `into` samples before a chunk ends: a host's buffers fall anywhere.
   for (const int chunk : { 32, 64, 512 })
      for (const int into : { 1, 239, 240, 241, 512 }) {
         if (into > chunk) continue;
         Instrument stolen, fresh;
         stolen.on(kOld);
         stolen.play(9600);
         const int strike = stolen.now();
         stolen.on(kNew);
         stolen.play(into);
         stolen.play(4800, chunk);
         useOnce(fresh);
         fresh.on(kNew);
         const int start = fresh.now();
         fresh.play(4800);
         // The first sample that reaches a tenth of the note's level, against a free voice's.
         const float mark = 0.1f * fresh.level(start, start + 2400);
         int a = strike + kFade, b = start;
         while (a < stolen.now() - 1 && stolen.level(a, a + 1) < mark) ++a;
         while (b < fresh.now() - 1 && fresh.level(b, b + 1) < mark) ++b;
         const int late = (a - strike - kFade) - (b - start);
         check(mark > 1e-4f && std::abs(late) <= 1,
               "chunk " + std::to_string(chunk) + ", struck " + std::to_string(into) + " before its end: the new note is "
               + std::to_string(late) + " samples late");
      }
}

static void testLikeUnused() {
   for (int mode = 0; mode < kEnvelopeModes; ++mode)
      for (const bool released : { false, true }) {   // the old note: held, or ringing out
         Instrument stolen(1, mode), fresh(1, mode);
         stolen.on(kOld);
         stolen.play(9600);
         if (released) stolen.off(kOld);
         stolen.on(kNew);
         stolen.play(kFade);
         const int start = stolen.now();
         stolen.play(9600);
         useOnce(fresh);
         fresh.on(kNew);
         const int from = fresh.now();
         fresh.play(9600);
         const float d = difference(stolen, start, fresh, from, 9600), level = fresh.level(from, from + 9600);
         check(level > 1e-3f && d < 1e-3f * level,
               "envelope mode " + std::to_string(mode) + (released ? ", old note ringing out" : ", old note held")
               + ": like a free voice (level " + std::to_string(level) + ", off by " + std::to_string(d) + ")");
         // And its first millisecond against a voice never used at all: nothing left over jumps in.
         Instrument unused(1, mode);
         unused.on(kNew);
         const int first = unused.now();
         unused.play(kFade);
         check(difference(stolen, start, unused, first, 48) < 0.02f * level, "   and starts as on a voice never used");
      }
}

static void testShortNote() {
   for (const int held : { 48, 96, 200 }) {   // 1, 2 and 4 ms
      Instrument stolen, fresh;
      stolen.on(kOld);
      stolen.play(9600);
      stolen.on(kNew);
      stolen.play(held, held);
      stolen.off(kNew);
      stolen.play(kFade - held);
      const int start = stolen.now();
      stolen.play(held, held);
      stolen.play(9600);
      useOnce(fresh);
      fresh.on(kNew);
      const int from = fresh.now();
      fresh.play(held, held);
      fresh.off(kNew);
      fresh.play(9600);
      const float d = difference(stolen, start, fresh, from, 9600), level = fresh.level(from, from + 9600);
      check(d <= 1e-3f * level, "a " + std::to_string(held) + "-sample note is as short as on a free voice (level "
            + std::to_string(level) + ", off by " + std::to_string(d) + ")");
      stolen.play(48000 * 20, 512);
      check(!stolen.holds(kNew) && stolen.vm.activeCount() == 0, "and it ends");
   }
}

static void testNewestWins() {
   Instrument in;
   in.on(kOld);
   in.play(9600);
   in.on(kNew);
   in.play(96);
   in.on(kThird);
   check(in.holds(kThird) && !in.holds(kNew), "the third note takes the waiting note's place");
   in.play(9600);
   in.off(kNew);
   in.off(kOld);
   in.play(4800);
   check(in.holds(kThird) && in.level(in.now() - 2400, in.now()) > 1e-4f, "it plays on when the other keys are let go");
   in.off(kThird);
   in.play(48000 * 20, 512);
   check(!in.holds(kThird) && in.vm.activeCount() == 0, "and ends with its own key");

   Instrument chord(4);
   for (int k = 0; k < 4; ++k) chord.on(40 + k);
   chord.play(9600);
   for (int k = 0; k < 6; ++k) chord.on(60 + k);
   chord.play(4800);
   bool newest = !chord.holds(60) && !chord.holds(61);
   for (int k = 2; k < 6; ++k) newest = newest && chord.holds(60 + k);
   check(newest, "six notes at once on four voices: the last four play");
}

static void testEverythingReachesIt() {
   auto waiting = [](Instrument& in) {
      in.on(kOld);
      in.play(9600);
      in.on(kNew);
      in.play(48);
   };
   {
      Instrument in;
      waiting(in);
      in.vm.reset();
      const int cut = in.now();
      in.play(9600);
      check(in.level(cut + 300, in.now()) == 0.0f && in.vm.activeCount() == 0, "a reset drops the waiting note");
   }
   for (const bool channelMode : { false, true }) {
      Instrument in;
      waiting(in);
      if (channelMode) in.midi(0xB0, 123, 0);
      else in.vm.allNotesOff();
      in.play(48000 * 20, 512);
      check(!in.holds(kNew) && in.vm.activeCount() == 0,
            channelMode ? "all notes off (CC 123) ends the waiting note" : "releasing every note ends the waiting note");
   }
   {
      Instrument in;
      in.midi(0xB0, 64, 127);
      waiting(in);
      in.off(kNew);
      in.play(4800);
      check(in.holds(kNew) && in.level(in.now() - 2400, in.now()) > 1e-4f, "the pedal holds a note let go while it waited");
      in.midi(0xB0, 64, 0);
      in.play(48000 * 20, 512);
      check(!in.holds(kNew) && in.vm.activeCount() == 0, "and pedal up ends it");
   }
}

int main() {
   testStart();
   testLikeUnused();
   testShortNote();
   testNewestWins();
   testEverythingReachesIt();
   if (g_fails == 0) std::printf("ALL PASS\n");
   else              std::printf("%d FAILED\n", g_fails);
   return g_fails ? 1 : 0;
}
