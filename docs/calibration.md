# Teach each box its stops

Adults only. Read the [firmware notes](../firmware/README.md) and open Setup on the phone. Secure the servo. Start with the horn off. Keep the plug accessible and hands clear. **Unplug at the first sign of binding, buzzing, heat or resets.** Check supply and breakout ratings for your hardware.

## Centre the shaft

1. Choose **Request calibration**. Within 30 seconds, hold **6 alone** on the box for just over a second and release it. The servo receives 1500 µs. A small or invisible movement is normal.
2. Let it settle and unplug. Attach the fork with the [paper fork pattern](patterns.pdf#page=3) as a reference. Point the hub arrow straight up at the nearest spline. Never turn the shaft by force. The centre window sits 17° away from this reference.
3. Brace the lid and guard the mechanism. Reconnect breakout power, reopen the [phone page](../firmware/README.md#open-setup) and repeat step 1 with the fork fitted.

## Mark nine windows and Blank

Number the windows 1–9 from left to right, top row first. Select **9** as a starting point. Selection alone never moves the fork. Tap **+5** once to see which way it turns. Steps are microseconds of pulse width. Let each move settle. Use 10 µs steps in clear space and 5 µs to finish.

Select a window, centre its face and tap **Mark**. Check the value appeared in the right cell and every other face is hidden. Work towards one end of the arc, then back through the other stops. Either pulse direction is valid.

**7 → 4 → 8 → 5 → 9 → 6 → 1 → Blank → 2 → 3**

At **Blank** all faces disappear. Check each mark from both directions. The software requires at least 10 µs between neighbours and accepts 750–2250 µs. The mechanism can run out of travel sooner. If a stop is unreachable, unplug and check the horn position and clearances. Never drive into a hard stop.

**Save & lock** stores all ten positions on this box and cuts the control signal. The supply remains live. Tap 6 or Cancel to abandon a draft. Losing phone contact for 30 seconds or leaving the draft untouched for five minutes also abandons it. If a command loses its reply, check the pulse and fork before trying again.

## Check the result

Restart with all buttons released. In practice try every corner, each neighbouring pair and all four together. Check that only one face appears at each stop. Start a round. If the high chirp comes before the face settles, increase **Movement timing** in Setup and save again. Increase travel time for long swings or settling time for wobble. These settings delay the cue. Recalibrate after moving the horn or replacing a servo.
