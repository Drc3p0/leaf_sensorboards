# Weatherproofing the leaf sensor boards

Notes for whoever takes the leaf sensor boards outdoors. The three bank boards sit
in an unsealed box with a leaf poking in, so they will see potential rain splash, dew
every morning, pollen, dust, and bugs. Conformal coating protects the solder joints
and traces. It cannot go on the sensors, so most of this is about what to
mask, what to put in front of each sensor instead, and how to check that
nothing changed.

## Quick reference

Rules that apply to every board:

1. Never coat a sensing surface. A coated sensor will need to be replaced.
2. Protection goes in front of a sensor as a separate, flat, replaceable
   part (a window or a membrane), never on it. A separate part has a constant
   effect that can be measured once and corrected for.
3. Conformal coating: No silicone. Silicone outgassing is a known risk to optical
windows inside an enclosure, where siloxane vapour condenses on the coolest
surfaces and leaves a film that does not wipe off. Acrylic conformal coating is the safest bet. Recommended coating: MG Chemicals 419D acrylic, brushed, under a fume hood that
   exhausts outdoors. Sensors and all six Qwiic connectors masked.
1. Record baseline readings before coating and repeat them after, and again
   after adding windows, so each step's effect is known.
2. Run the firmware self-test after any coating, rework, or recabling.

Per-board summary. Details and reasons follow in the rest of the document.

| Bank | Where it sits | Sensors (designators) | Connectors to mask | Protection in front of the sensors |
| --- | --- | --- | --- | --- |
| A | Top arm, faces the sky | AS7341 (U101), VEML7700 (U102) | J101, J102 | One glass window over both sensors (borosilicate cover slip or fused silica; cast acrylic if glass is unavailable). No hood. Tilt the arm slightly so water runs off. |
| B | Under the leaf, faces up at the underside | AS7341 (U201), MLX90614 (U202) | J201, J202 | Glass over the AS7341 as on bank A. Polyethylene IR film on a short standoff ring over the MLX90614. Drip lip along the board edge. No roof. |
| C | 45 degree arm, looks down at the top of the leaf | AS7341 (U301), SHTC3 (U302) | J301, J302 | ePTFE membrane patch over the SHTC3 port (mandatory). Short printed roof over the arm. Glass over the AS7341 only if the install is long or dusty. |

Window all three AS7341s or none of them, so the three spectral channels stay
comparable without a per-bank correction.

What each sensor is as built, what happens to it outdoors with nothing added,
what can be added in front of it, and what that buys. Conformal coating is a
separate matter from all of this: it goes on every board, up to the base of
each sensor's sidewall, and never on a sensing surface (see "Coating").

| Sensor (bank) | How the sensor is built | What happens when left bare outdoors | What can be added to protect it | effects of protection layer | Verdict |
| --- | --- | --- | --- | --- | --- |
| AS7341 (A, B, C) | Sealed package, die under a glass window | Part survives. Dust, pollen and dew on the window scatter light; spectral channels skew and counts drift down with no error flag. Needs periodic wiping. | Flat glass window (borosilicate cover slip or fused silica) in front | Window takes the dirt and dew instead; it is wipeable and replaceable. Constant few-percent loss, measured once and divided out. | Protection optional for short runs. Recommended for long runs. Protect all three AS7341's or none. |
| VEML7700 (A) | Sealed package, die under clear molding | Part survives. Same optical fouling as the AS7341; years of direct sun can slightly yellow the molding. | Shares bank A's glass window | Same as above. | Same as the AS7341 on bank A: Protection optional for short runs. Recommended for long runs. |
| MLX90614 (B) | Hermetic metal can with a silicon IR window | Part survives. Dew or dirt on the window reads as a cooler or warmer scene, no error flag; clears when it dries or is wiped. | Polyethylene IR film on a standoff ring (glass and acrylic block its 8 to 14 µm band) | Film takes the dew. Constant loss absorbed by the sensor's emissivity setting, set once against an ice-water check. Film must stay taut and clean. | Protection optional. Without it, distrust readings after a dew event until the optics dry. |
| SHTC3 (C) | Open port to the air; the humidity element is exposed by design | Part degrades. Humidity above about 80% for long periods causes a reversible offset (fixable by Sensirion's bake and rehydrate procedure). Dust, salt and chemical contamination cause permanent drift. | ePTFE membrane patch over the port | Dust and salt stay out. Equilibrium humidity and temperature readings unchanged; response to a change is slower. Reversible offset still possible in sustained high humidity. | Mandatory for any deployment longer than a bench test. |

## Why the sensors can't be coated

The AS7341 (one per bank) has interference filters deposited on the die under
a glass window. Any film on that glass changes the spectral response in a
way that depends on film thickness and age, so it cannot be calibrated out
later. The top face is too small to mask partially; cover the whole top.

The VEML7700 on bank A is a clear-top optical package. Coating shifts its lux
calibration the same way.

The MLX90614 on bank B reads long-wave infrared, 8 to 14 microns. Glass,
acrylic, and most clear plastics are opaque there. A film over its window
attenuates the scene and radiates at its own temperature, which shows up as
degrees of error. Only the window matters; the metal can body is thermally
indifferent to a coat (see the note under "Coating").

The SHTC3 on bank C has an open port to the air by design. Coating must never
reach it, and solvent vapour during cure can contaminate the humidity element
even when the port is masked. Mask it fully, let the coating cure completely
under ventilation, and air the boards out before they go in a box.

If a sensor has already been coated, replace it. Solvent will not restore the
factory response.

## Materials

- [MG Chemicals 419D Premium Acrylic Conformal Coating](https://www.digikey.com/en/products/detail/mg-chemicals/419D-55ML/9657990),
  55 mL bottle with brush. Data sheet:
  [419D TDS](https://mgchemicals.com/downloads/tds/tds-419d-l.pdf). Safety
  data sheet:
  [419D SDS](https://www.mgchemicals.com/downloads/msds/01%20English%20Can-USA%20SDS/sds-419d-l.pdf).
  Any single-part acrylic conformal coating (Chemtronics Konform AR,
  Electrolube APL and similar) behaves the same way.
- [3M Kapton (polyimide) Electrical Tape 92, 1/2 inch](https://www.digikey.com/en/products/detail/3m/92-AMBER-1-2-X36YD/1630230)
  for masking. Sensirion's
  [SHTxx handling instructions](https://sensirion.com/media/documents/6D95AA80/6840311F/HT_Handling_Instructions_SHTxx.pdf)
  name this tape specifically (with 3M Tissue Tape, Nitto EM-310 and Tesa HAF
  58470) as safe to put on the sensor, because the adhesive matters as much
  as the film. Use one of those four, not generic Kapton.
- Window glass for the light sensors: borosilicate microscope cover slips,
  such as
  [Corning 18 x 18 mm](https://www.sigmaaldrich.com/US/en/product/sigma/cls285518),
  or fused silica if the lab has it. The bank boards are 19 x 25 mm or
  smaller, so an 18 mm square will not fit everywhere; smaller round cover
  slips or a cut piece may be needed. Check against the board before buying
  a box.
- IR window for the MLX90614: thin polyethylene film. Edmund Optics sells it
  cut to size as an
  [IR Material Window](https://www.edmundoptics.com/p/12quot-x-12quot-translucent-ir-material-window/2595/),
  0.38 mm, specified for 8 to 14 microns.
- Membrane for the SHTC3: an adhesive-backed ePTFE vent patch of the kind
  sold for enclosure vents and microphone ports.
- Dielectric grease for the mated Qwiic connectors.

### About the coating choice

Acrylic rather than silicone or urethane, for two reasons. Acrylic can be
reworked: solvent softens it, so a mistake can be cleaned up and recoated.
Cured silicone cannot, and silicone outgassing is a known risk to optical
windows inside a closed box, where siloxane vapour condenses on the coolest
surfaces and leaves a film that does not wipe off. Those are the reasons;
note that Sensirion's own compatible-coating list in the handling
instructions includes two silicone coatings (Dowsil 1-2620 and 1-2577), so
the humidity sensor is not the objection. The optics and reworkability are.

419D is not on Sensirion's compatible list (which has Humiseal 1B51NSLU,
Dowsil 1-2620, Dowsil 1-2577, Chemtronics UR-101 and Loctite 3900). It is
widely used and the SHTC3 is masked during application, but it has not been
qualified by Sensirion. Coat one spare set first, run the checks below, and
only then do the rest.

If UV curing equipment is available,
[MG Chemicals 4200UV](https://mgchemicals.com/downloads/tds/tds-4200uv-l.pdf)
is an alternative: UV cure in seconds, with a secondary moisture cure that
finishes shadowed areas within about 24 hours. Same masking, same
ventilation, same test-on-a-spare rule.

## Coating

### Safety

Apply and cure 419D under a chemical fume hood or a vent hood that exhausts
outdoors. The solvent carrier is flammable and an eye and respiratory
irritant; read the SDS for the specific product before opening it. With no
hood, work outside or at an open window with a fan pulling air away from
you. Never in a closed room, and never over a soldering station's fume fan,
which only stirs the vapour around. Safety glasses, nitrile gloves, lid on
between coats, nothing hot nearby. Keep the ventilation running through the
full cure, not just the application: a surface that feels dry is still
releasing solvent, and that solvent ends up on the sensors if the boards are
boxed early.

### Before coating

1. Run the firmware self-test (see the README) and save several sets of
   readings under repeatable conditions: a fixed light source at a fixed
   distance and angle for the AS7341s and VEML7700, a stable temperature
   target filling the MLX90614's field of view, and a note of the air
   temperature and humidity for the SHTC3. Record gain and integration time.
   These are the baseline that every later step is compared against.
2. Disconnect power and unplug the cables. Start with clean, dry boards.

### What to mask

Use the tape from the materials list. Press the edges down so adhesive stays
off the optics and out of the humidity port.

- Bank A: U101 (AS7341), U102 (VEML7700), J101, J102.
- Bank B: U201 (AS7341), U202 (MLX90614), J201, J202.
- Bank C: U301 (AS7341), U302 (SHTC3), J301, J302.

The AS7341 and VEML7700 each get a tape dot covering the whole top face,
pressed flat so the edge seals. The SHTC3 gets its top face covered the same
way, with particular care at the edge nearest its port. Tape goes on the top
face only, not down the sides: these three are leadless packages (OLGA, LGA,
DFN) whose solder joints are at the package edge and underneath, so the
sidewall has to stay reachable for the coating. For the MLX90614, mask at
least the window; a
flat piece of tape over the whole top of the can is the simplest way to be
sure. Coating on the can body itself is harmless (a 25 micron acrylic film
adds negligible thermal resistance and mass; the only change is the can's
emissivity, which shifts package gradients by fractions of a degree under
direct sun or fast transients and not at all in a shaded box), so there is
no need to wrap the cylinder.

The six Qwiic connectors must be masked: coating in the contacts ruins them.
The test pads (TP1xx, TP2xx, TP3xx) and the two pull-up solder jumpers on
bank A (JP101, JP102) can be coated unless you expect to probe or change
them later; leaving SDA, SCL and GND pads reachable is convenient.

Everything else (the TCA9543A switches, the AP2112K regulators, passives) is
coated.

### Applying 419D

1. Brush a thin, even layer over the exposed solder joints, component leads
   and traces outside the masked areas, both sides of the board if both have
   parts. At each masked sensor, bring the coating right up to the base of
   the package sidewall: that is where the solder joints of the AS7341,
   VEML7700 and SHTC3 are, and a bare margin there is where condensation
   would bridge the pads. Keep it thin at the sidewall, a wetted edge rather
   than a fillet, so capillary action does not carry it up the side and under
   the tape onto the top face. Sensirion's handling instructions allow
   coating around the SHTC3 provided the top surface stays free. The
   MLX90614 is through-hole, so its joints are on the far side of the board;
   coat them there. Avoid pooling anywhere.
2. Film thickness 25 to 75 µm per the TDS. Dry to handle in about 10
   minutes; full cure 24 hours at room temperature, or a heat cure (65 °C
   for 30 min, up to 120 °C for 5 min) if an oven is available. Keep the
   hood running throughout.
3. Remove all masking. Inspect every optical surface, the humidity port and
   the connector contacts with magnification before reconnecting anything.
   If coating reached a sensor, replace the sensor.
4. Repeat the baseline readings (next section) before adding any windows,
   so coating effects and window effects stay separable.
5. Once the boards are connected, a small amount of dielectric grease on
   each mated Qwiic connector keeps water out of the contacts.

## Checking the boards after coating

Power-cycle and look for `ALL 31 CHECKS PASSED` in the serial monitor. The
self-test proves communication, power rails, switch isolation and
checksum-clean data. It would catch gross optical damage, say a coated
window knocking counts down by a third. It does not verify calibration, and
a sensor with a partly obscured window can still pass. Hence the baseline:

- Light: repeat the baseline test with the same source, position, gain and
  integration time. Compare each AS7341 channel and the VEML7700 lux value
  to the pre-coating numbers.
- IR temperature: aim the MLX90614 at the same stable target, filling its
  field of view, window dry.
- Humidity: compare the SHTC3 against a reference hygrometer in the same air
  after both have settled.

When a window is added later, repeat the light test with and without the
glass and keep the per-channel ratio with the data; that ratio is the window
correction.

Cheap percent-level references if no instruments are at hand:

- Humidity: a saturated salt solution in a sealed container. NaCl gives
  about 75% RH, MgCl₂ about 33%, each good to roughly 1 to 2%.
- IR temperature: a stirred ice-water slurry viewed up close is a 0 °C
  blackbody for practical purposes (water emissivity about 0.96).
- Light is the hard one without a reference meter. A fixed LED at constant
  current in a dark fixture repeats to about a percent, but only if its
  temperature is also held steady.

## How the bare sensors hold up outdoors

None of them die from humid air. The failure modes are contamination and
drift, roughly from toughest to most delicate:

- MLX90614: hermetically sealed metal can with a silicon window, properly
  outdoor-grade. Dirt or dew on the window skews readings until cleaned or
  dried; nothing permanent.
- VEML7700 and AS7341: not actually open. The die sits under clear mold
  compound (VEML) or a glass window (AS7341), so humidity affects them like
  any plastic IC. The outdoor failure is optical: dust, pollen and droplets
  scatter and attenuate light, and the spectral channels skew before
  brightness obviously drops. Bank A weathers fastest; years of direct sun
  can slightly yellow the VEML's clear epoxy.
- SHTC3: the only genuinely open element. It survives outdoors but drifts.
  Long periods above about 80% RH cause a reversible offset, recoverable
  with Sensirion's reconditioning procedure from the handling instructions:
  bake at 100 to 105 °C below 5% RH for 10 hours, then rehydrate at 20 to
  30 °C and about 75% RH for 12 hours (a saturated NaCl solution in a sealed
  container gives that humidity). Dust, salt and VOC contamination cause
  slower one-way drift. Hence the membrane.

### What that means for protection

Two separate questions get mixed up here, so to be explicit:

- Conformal coating protects the board: solder joints, traces, the I2C
  lines. It is about keeping the chain talking through condensation. It
  never goes on a sensor, so "does this sensor need coating" is not a
  question; the answer is always no.
- Windows, membranes and hoods protect the sensing surfaces. By the list
  above, only the SHTC3 needs that to survive. The MLX90614, AS7341 and
  VEML7700 survive outdoors bare; what they lose without protection is
  reading quality, from dirt and dew on their optics, not the part itself.

So for a short deployment, bare sensors on coated boards is a legitimate
choice everywhere except bank C's humidity port. The per-board plan that
follows is about keeping the data clean over a longer run, and each item in
it can be weighed against how long the boards will be out and how often
someone can wipe a window.

## Protecting the sensors: the per-board plan in detail

### Bank A: top arm, faces the sky (AS7341 U101, VEML7700 U102)

The exposed board. It looks straight up, so it takes rain, dew, pollen and
direct sun, and it cannot be hooded without shading what it measures. It
needs a window: one flat piece of glass over both sensors, supported at its
edges, parallel to the board, as close to the sensors as the frame allows so
neither field of view is clipped. Calibrate the window in once (with/without
ratio per channel) and keep the ratio with the data. Tilt the arm a few
degrees if the mount allows so water runs off rather than pooling. Clean the
window on a schedule: this board's counts drift down as dirt builds up, with
no error flag to say so. This is the one board where a hydrophobic treatment
on the outside of the window would be helpful.

### Bank B: under the leaf, faces up (AS7341 U201, MLX90614 U202)

Sheltered from direct rain by the leaf, but it faces upward, so dew still
forms on it, and the MLX90614 is the sensor most affected by a fogged
window. Two different windows, because the two sensors see different light.
The AS7341 takes the same glass as bank A. The MLX90614 cannot: glass and
acrylic are opaque at 8 to 14 microns. It takes the polyethylene IR film,
mounted taut on a short printed ring so it sits a few millimetres off the
can and touches nothing. The film attenuates the leaf's signal and adds its
own emission at the film's temperature; with the film at ambient and the
loss constant, the MLX90614's programmable emissivity value (an EEPROM
setting, see the Melexis datasheet) absorbs it as one correction. Set it
once against the ice-water check. Keep the film taut and clean; a sagging or
dusty film reads as a slightly different scene temperature with no error
flag. A drip lip along the board edge keeps stem runoff off the sensors. No
roof, since a roof would block the view of the leaf.

Fallback if the IR film is skipped: leave the MLX90614 bare, and treat every
reading taken after a dew event as suspect until bank C's humidity comes
back down. The firmware already flags that condition.

### Bank C: 45 degree arm, looks down at the leaf top (AS7341 U301, SHTC3 U302)

The easiest board. It points partly downward, so a short printed roof over
the arm keeps direct rain off without entering the AS7341's field of view,
and the angle sheds dew.

The SHTC3 gets an ePTFE membrane patch over its port regardless of anything
else. It is the only genuinely open sensing element on the rig, and dust or
salt on it is permanent drift, so this is the one protection that counts as
mandatory. A membrane does not change the humidity or temperature the sensor
settles to; it only slows how fast it follows a change. Keep the air volume
under the membrane as small as possible. Sensirion's
[SF2 filter cap](https://sensirion.com/products/catalog/SF2-filter-cap)
is the model to buy or copy (a 0.13 mm membrane, 1.5 micron pores, over a minimal
cavity, IP67), though it fits the SHT2x/SHT4x footprint rather than the
SHTC3.

The AS7341 can usually go without a window under the roof. Add the same
glass as the other banks only if the deployment is long or dusty, and then
add it to all three.

### Window materials

For the AS7341 and VEML7700: anything clear in the visible that still passes
415 nm, where the AS7341's F1 channel sits. That is near where many plastics
begin to absorb; polycarbonate is the usual offender. Fused silica,
borosilicate and cast acrylic are all fine. Expect a few percent of flat loss
plus a small per-channel tilt, which the with/without calibration removes.
Check the transmission curve of the actual sheet rather than trusting the
material name.

For the MLX90614: something transparent at 8 to 14 microns. Thin polyethylene
is the cheap answer; ordinary LDPE bag film also passes long-wave IR but is
thinner and tears. Silicon, germanium or zinc selenide windows are the
optical-grade version (at optical-grade prices).

For the SHTC3: ePTFE membrane as above.

### Things that do not work

Anything applied to the sensing surface itself: coating, nano-coatings,
hydrophobic sprays, clear tape left in place. Hydrophobic treatment on the
outside of a window is fine. On the sensor, no.

## Box characteristics

The boards live in a weather-protective box whose cover opens for a minute
or two at intervals as part of the experiment (readings in fresh air versus
readings in the enclosed volume). That changes several things compared with
a sealed instrument enclosure:


- In sun the box runs warmer than the outside air.
  Warm box air holds the same water at a lower relative humidity, so by day
  the enclosed readings will be drier and warmer than the fresh-air ones, and opening a warm box
  does not cause condensation: incoming air meets surfaces warmer than its
  dew point. The dew risk is the other end of the day. After sunset a thin
  box, and anything facing the open sky, radiates heat and can drop below
  the air temperature; bank A's window, which points straight up, is the
  first thing to fog, box open or closed. Expect potential fogged optics from around
  sunset until the sun has warmed things again, and use the SHTC3's pegged
  humidity line as the flag. The per-board windows, hoods and drip lips are
  what limit the damage; the box itself neither causes nor prevents it.
- Each open and close is also a temperature step. The SHTC3 and the
  MLX90614's body temperature will swing by whatever the box-to-ambient
  difference is, and the AS7341s read differently warm than cool. Another
  reason to treat the first readings after each transition as settling.
- Readings during the transition are neither fresh-air nor enclosed. Treat
  the first readings after each open and each close as settling, and log
  which state the cover is in alongside every reading so the two populations
  can be separated later. The firmware currently does not know about the box cover behavior.
- The mesh gasket still matters for rain and bugs. Fine mesh over any openings, and a lip or channel to direct water away from electronics.

## Box-level contamination concerns

- Dew. Surfaces that face the night sky radiate heat and fall below the air
  temperature, so from evening until the morning sun they collect
  condensation. That might fog the optical windows and quietly skews the
  MLX90614, because water absorbs long-wave IR and a fogged window reads
  closer to droplet temperature, with no error flag. Design around it: hoods
  and drip lips, apertures angled down where possible, and treat data as
  suspect whenever the SHTC3 reads pegged humidity. That reading is a free
  "optics are fogged" signal.
- Bugs. Vented boxes collect spiders and ants reliably. Fine mesh on every
  vent.
- Corrosion. Bare-PCB corrosion and condensation across I2C traces show up
  as flaky-bus behaviour, intermittent NACKs/SDA signals. That is what the conformal
  coating is actually for.
- IP ratings. Nobody can put an IP rating on these boards. IP ratings
  certify enclosures, not components. The useful question is which parts
  tolerate outdoor air and what the coating has to avoid, which is what this
  document covers.
