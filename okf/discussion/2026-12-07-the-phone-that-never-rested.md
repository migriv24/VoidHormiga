---
type: Discussion
title: The phone that never rested
description: "The author shared a database from a phone and the laptop found nothing, and sharing emptied the phone's battery. Hormiga's Android shell drew a frame at every vsync for as long as it was open, held the Wi-Fi multicast lock in the background, and let the phone sleep while it was the one being looked for; Discover said 'Looking...' forever with nothing to try. Hypotheses on why these shipped."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-07T00:00:00Z
---

# The phone that never rested (2026-12-07)

## What happened

The author, on 0.5.x: sharing over the same home Wi-Fi did not work (*"i tried
sharing from my phone, and on the computer, it couldn't find anything"*), and
*"sharing a database drains battery super quick"*. No logs were at hand.

What a review of the code found, none of it new in 0.5:

- **The Android shell drew at the screen's rate, always.** Its loop polled the
  looper without waiting whenever a window existed and drew a full frame each
  time: 60 to 120 a second, for as long as Hormiga was in front, whether
  anything moved or not. A phone left on the sharing screen, waiting for a
  laptop, spent its battery redrawing a still picture.
- **The multicast lock stayed held in the background.** It is taken while the
  LAN beacon runs, which is whenever a shared database with presence is open,
  and was let go only when the beacon stopped, never when the app left the
  front. A held lock keeps the Wi-Fi chip waking for every broadcast on the
  network.
- **A phone was findable only while in front, and nothing said so.** In the
  background Android pauses the app and soon freezes its process, and the
  beacon stops with it. Nothing kept the screen on while sharing, and the
  sharing screen did not ask the person to keep it open. Walking from the
  phone to the laptop is long enough for a screen to time out.
- **Discover gave nothing to try.** It listens and does not announce (a
  deliberate privacy choice), so when nothing arrives it said *Looking...*
  for good: no reason, no network shown, and no way to name the other
  device. Typed addresses existed only for members already in a database.

What was measured on the author's computer the same day: the Wi-Fi passes
multicast between devices (mDNS from two other devices arrived), and every
installed Hormiga had a Windows Firewall allow rule, on a network Windows calls
Public. So the network and the firewall are unlikely; the phone going to sleep
is the likeliest cause, and it is a hypothesis, not a reproduction.

## Hypotheses

1. **The shell was copied from a template that was a demo, and a demo's loop is
   always busy.** Interaction Combinators' Android shell, which this one
   follows, animates a canvas; drawing every vsync is right there. Hormiga's
   screens are still most of the time, and nobody asked again what the loop
   should do when nothing moves. *Would be wrong if* the template idles too
   and the continuous loop was added here on purpose.
2. **Battery is invisible in every test we run.** The harness, CI and a phone on
   a cable all have power; a frame rate is never measured on a phone running on
   its battery, and the author's phone is the only witness. *Would be wrong if*
   a test or a measurement had looked at the frame rate of an idle phone and
   passed it.
3. **Discovery was tested with both devices awake on a desk.** Every LAN test,
   from 2026-09-22 on, had a person at each screen or two processes on one
   computer. The step between pressing Share and opening Discover elsewhere,
   during which a real phone goes to sleep, was never part of a test. *Would be
   wrong if* a recorded test had shared from a phone, let it sleep, and found
   it anyway.
4. **The quiet Discover was a privacy decision whose cost was never written
   down.** Not announcing while looking is right; what it costs (a network
   that drops the host's announcements leaves the joiner with nothing) was not
   paired with a way out. *Would be wrong if* a fallback had been considered
   and refused.

## What changed

Released in 0.5.5 (2026-12-08): the Android shell draws at the screen's rate only while something moves
(a finger, a glide, typing, and 2.5 s after any touch or system event) and
otherwise wakes four times a second; the multicast lock is held only while the
app is in front; the screen stays on while the phone shares or joins, and its
sharing screen says why and shows its address; after eight seconds with
nothing found, Discover says what keeps devices apart, shows this device's
network, and asks by address (the same join, with the code and the Allow).
**Not verified on a phone yet**: the frame rate and the battery use are to be
measured by the author.
