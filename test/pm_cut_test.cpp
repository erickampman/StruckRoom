// test/pm_cut_test.cpp: cutting the sound off must not click.
//   1. All Sound Off (CC 120) and a reset fade out: no jump, and silence soon after
//   2. All Sound Off leaves other channels' notes exactly as they were
//   3. a note played right after the cut still sounds
// Prints "ALL PASS" on success.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

#include "VoiceManager.hpp"
#include "pm_midi.h"
#include "pm_params.h"

static int g_fails = 0;
static void check(bool ok, const char* what) {
   std::printf("%s: %s\n", ok ? "ok" : "FAIL", what);
   if (!ok) ++g_fails;
}

static constexpr int kBlock = 64;

struct Instrument {
   std::unique_ptr<VoiceManager> vm;
   std::vector<float> left, right;   // everything played so far
   explicit Instrument(double sampleRate = 48000.0) : vm(std::make_unique<VoiceManager>(sampleRate, kBlock)) {
      set(MIDIParamItemChannelFilterValue, 0);
      set(MIDIParamItemGroupFilterValue, 0);
      set(MIDIParamItemVoiceCount, 4);
   }
   void set(MIDIParamItem item, float v) {
      vm->setVoiceManagerParameter(MODULE_PARAM_ADDRESS(ModuleParamKindMIDI, ModuleInstance1, item), v);
   }
   void midi(uint8_t status, uint8_t a, uint8_t b) { vm->handleMIDIMessage(pm::fromMidi1Bytes(status, a, b)); }
   void play(int blocks) {
      for (int k = 0; k < blocks; ++k) {
         float L[kBlock] = {}, R[kBlock] = {};
         vm->process(kBlock, L, R);
         left.insert(left.end(), L, L + kBlock);
         right.insert(right.end(), R, R + kBlock);
      }
   }
   size_t now() const { return left.size(); }
   float level(size_t from, size_t to) const {
      float p = 0.0f;
      for (size_t i = from; i < to; ++i) p = std::fmax(p, std::fmax(std::fabs(left[i]), std::fabs(right[i])));
      return p;
   }
   float step(size_t from, size_t to) const {   // the largest jump from one sample to the next
      float p = 0.0f;
      for (size_t i = std::max<size_t>(from, 1); i < to; ++i)
         p = std::fmax(p, std::fmax(std::fabs(left[i] - left[i - 1]), std::fabs(right[i] - right[i - 1])));
      return p;
   }
};

// Cut at 16 moments, to catch the wave at its top as well as near zero.
static void testNoClick(double sampleRate, bool reset) {
   float level = 0.0f, usual = 0.0f, jump = 0.0f, left = 0.0f;
   const int start = int(0.28 * sampleRate / kBlock);
   for (int k = 0; k < 16; ++k) {
      Instrument in(sampleRate);
      in.midi(0x90, 48, 100);
      in.midi(0x90, 55, 100);
      in.play(start + k);
      const size_t cut = in.now();
      if (reset) in.vm->reset();
      else       in.midi(0xB0, 120, 0);
      in.play(int(0.05 * sampleRate / kBlock));
      level = std::fmax(level, in.level(cut / 2, cut));
      usual = std::fmax(usual, in.step(cut / 2, cut));
      jump  = std::fmax(jump, in.step(cut, in.now()));
      left  = std::fmax(left, in.level(cut + size_t(0.006 * sampleRate), in.now()));
   }
   std::printf("   %s, %.0f Hz: level %.3f, usual step %.5f, largest after the cut %.5f, left after 6 ms %g\n",
               reset ? "reset" : "All Sound Off", sampleRate, level, usual, jump, left);
   // A 5 ms half cosine's steepest step is pi / 2 / (0.005 * rate) of the level.
   check(level > 0.005f && jump < 1.1f * usual + float(1.6 / (0.005 * sampleRate)) * level, "the cut doesn't click");
   check(left < 1e-3f * level, "it is silent after the fade");
}

static void testOtherChannel() {
   Instrument with, without;
   for (Instrument* in : {&with, &without}) {
      in->midi(0x90, 48, 100);
      in->play(100);
   }
   with.midi(0xB1, 120, 0);
   for (Instrument* in : {&with, &without}) in->play(100);
   check(without.level(0, without.now()) > 0.005f && with.left == without.left && with.right == without.right,
         "All Sound Off on another channel changes nothing");
}

static void testNextNote() {
   Instrument in;
   in.midi(0x90, 48, 100);
   in.play(200);
   const float first = in.level(0, in.now());
   in.midi(0xB0, 120, 0);
   in.midi(0x90, 48, 100);
   const size_t again = in.now();
   in.play(200);
   check(in.level(again + 1000, in.now()) > 0.3f * first, "a note right after the cut sounds");
}

int main() {
   for (const double rate : {44100.0, 48000.0, 192000.0})
      for (const bool reset : {false, true}) testNoClick(rate, reset);
   testOtherChannel();
   testNextNote();
   if (g_fails == 0) std::printf("ALL PASS\n");
   else              std::printf("%d FAILURE(S)\n", g_fails);
   return g_fails ? 1 : 0;
}
