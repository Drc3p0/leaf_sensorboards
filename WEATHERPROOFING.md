# Weatherproofing the leaf sensor boards

Notes for whoever takes the v2 r2 boards outdoors. The three bank boards sit
in an unsealed box with a leaf poking in, so they will see rain splash, dew
every morning, pollen, and bugs. The plan was always to conformal coat the
boards. The problem is that four of the parts on them are sensors that stop
being accurate the moment anything touches the sensing surface, so this is
mostly about what not to coat and what to do instead.

## Why the sensors can't be coated

Don't spray the sensors. Not a light pass, not a thinned coat. Specifically:

The AS7341s (one per bank) have interference filters deposited on the die
under a glass window. Any film on that glass, or coating that wicks under the
edge of the package, changes the spectral response, and not in a way you can
calibrate out later because the error depends on how thick the film ended up
and how it ages. The package is too small to mask partially; cover the whole
thing.

The VEML7700 on bank A is a clear-top optical package. Same story: coating
shifts its lux calibration.

The MLX90614 on bank B reads long-wave IR, 8 to 14 microns. Acrylic, glass,
and most clear plastics are opaque there. A film over its window attenuates
the scene and radiates at its own temperature, which shows up as degrees of
error. Only the window matters though; the metal can body is fine to coat
(more on that further down).

The SHTC3 on bank C has an open port to the air, by design. Coating must
never reach it, and solvent vapor during cure can contaminate the humidity
element even without contact. Mask it fully, let the coating cure completely,
and air the boards out before closing the box.

If a sensor has already been coated, replace it. Solvent won't bring the
factory response back.

## Coating the rest of the board

Use an acrylic conformal coating, not silicone.

Silicone coatings outgas low-molecular-weight siloxanes for weeks after they
cure. Inside a closed or semi-closed box those vapours condense on the
coolest surfaces, which are exactly the optical windows and the SHTC3's
sensing element, and they leave a film that doesn't wipe off. Sensirion's
handling notes warn about silicone contamination specifically, and the same
mechanism fogs the AS7341 and VEML7700 windows. Silicone also can't be
cleanly reworked: solvents soften acrylic but not cured silicone, so a bad
spot means scraping which will alter the readings.

Recommended acrylic conformal coating: MG Chemicals 419D Premium Acrylic Conformal Coating.

Any single-part acrylic conformal coating should work (Chemtronics Konform AR,
Electrolube APL, etc).

Safety first, because this acrylic stuff is nastier than it smells like it should
be. Acrylic conformal coatings are carried in a solvent blend (typically
toluene, xylene, acetone and similar) that is an eye and respiratory
irritant and flammable. Apply it under a fume hood or a vent hood that
exhausts outdoors. If you don't have one, work outside or at an open window
with a fan pulling air away from you, never in a closed room, and never over
a soldering station's fan, which just stirs the vapour around. Wear safety
glasses and nitrile gloves. Keep the lid on between coats and keep it away
from anything hot. Let the boards cure fully in the same ventilated spot
before they go anywhere near the sealed box, otherwise the residual solvent
ends up on the sensors the same way silicone would. Read the safety data
sheet for the specific product; cure times and the exact solvent list vary.

Mask before spraying or brushing:

- All four sensors, as above. A kapton dot over each AS7341 and the
  VEML7700. For the MLX90614 a flat piece of tape over the top face is
  enough, no need to wrap the cylinder. The SHTC3 gets covered completely.
- All six JST-SH Qwiic connectors (J101/J102, J201/J202, J301/J302).
  Coating in the contacts ruins them. After the boards are coated and
  connected, a touch of dielectric grease on the mated connectors keeps
  water out.
- The test pads (TP1xx/2xx/3xx, including nRESET) are optional. Coat them
  unless you expect to probe the boards later, in which case leave SDA, SCL
  and GND reachable.

Everything else, the TCA9543A switches, the AP2112K regulators, passives
and solder jumpers, can be coated freely.

On the MLX90614 can specifically:
A roughly 25 micron acrylic film on the can body adds about 1e-4 m²·K/W of
conductive resistance, which is two or three orders of magnitude below the
convective resistance already at the surface, and negligible thermal mass.
The only real change is emissivity, bare metal around 0.1 versus coated
around 0.9, which alters how the can couples radiatively to its surroundings.
That matters under radiant asymmetry or fast transients (direct sun on the
can, rapid ambient swings) and shifts package gradients by fractions of a
degree. In a shaded box it is swamped by the sensor's ordinary gradient
sensitivity, which exists whether you coat or not. So: window masked, can
body coated, done.

## Protecting the sensing surfaces without changing the readings

Leaving the sensors bare and coating around them is fine for a prototype or
a short deployment. For anything longer, the sensors want protection too, and
it has to be a separate part in front of the sensor rather than something on
it. A window or membrane is flat, uniform and replaceable, so whatever it
costs you is constant and you can measure it once and divide it out. A coating
isn't.

A few ways to do that, which combine. The recommended approach for each
board comes first, then the general options those choices come from.

### Recommended approach for each board

**Bank A: top arm, faces the sky. VEML7700 + AS7341.** This is the exposed
one. It looks straight up, so it takes rain, dew, pollen and direct sun, and
it can't be hooded without shading the very thing it measures. It needs a
window. Use one flat piece over both sensors: borosilicate (a cover slip)
or fused silica if the lab has it, cast acrylic if not, mounted parallel to
the board and as close to the sensors as the window frame allows so neither
sensor's field of view is clipped. Calibrate the window in once with the
with/without ratio and keep that ratio with the data. Tilt the whole arm a
few degrees if the mounting allows, so water runs off instead of pooling,
and clean the window on a schedule; this board's counts drift down as dirt
builds up, with no error flag. Conformal coat everything else on the board
with the two sensors and both connectors masked. Of the three boards, this
is the one where a hydrophobic treatment on the outside of the window earns
its keep.

**Bank B: under the leaf, faces up at the underside. MLX90614 + AS7341.**
Sheltered by the leaf itself, so rain mostly misses it, but it faces upward
and dew still forms on it, and the MLX90614 is the sensor most sensitive to
a fogged window. Two different windows here because the two sensors see
different light: the AS7341 can share bank A's glass or acrylic choice, but
the MLX90614 needs polyethylene film (the Edmund IR window material, or
similar) in front of its can, since glass and acrylic are opaque at 8 to 14
microns. Mount the film taut on a short printed ring so it sits a few
millimetres off the can and isn't in contact with anything, and set the
MLX90614's emissivity correction once against the ice-water check. A drip
lip around the board edge keeps runoff from the leaf's stem off the sensors;
no roof, since a roof would block the view of the leaf. If you want to skip
the IR film, the fallback is leaving the MLX90614 bare and treating every
reading after a dew event as suspect until the SHTC3 on bank C comes back
down; the firmware already flags that condition.

**Bank C: 45 degree arm, looks down at the top of the leaf. SHTC3 +
AS7341.** The easiest of the three. It points partly downward, so a short
printed roof over the arm keeps direct rain off without entering the
AS7341's field of view, and the angle sheds dew. The SHTC3 gets an ePTFE
membrane patch over its port regardless; that is the one protection on the
whole rig that counts as mandatory, because the humidity element is the only
genuinely open one and dust or salt on it is permanent drift. If the build
goes to a sealed box, mount this board so the SHTC3 port faces outward
through the lid so it measures outside air rather than box air. The AS7341
here can usually go without a window under the roof; add the same glass as
the others only if the deployment is long or dusty.

**All three boards:** acrylic conformal coat with sensors and connectors
masked, dielectric grease on the mated Qwiic connectors, and a run of the
self-test after coating. Whatever windows you add, add them to all three
AS7341s or none, so the three spectral channels stay comparable to each
other without a per-bank correction.

### Windows, matched to what each sensor looks at

For the AS7341 and VEML7700, anything clear in the visible works as long as
it still passes 415 nm, where the AS7341's F1 channel sits. That is close to
where a lot of plastics start to absorb; polycarbonate is the usual offender.
Fused silica, borosilicate (a microscope cover slip is borosilicate and
conveniently thin), or cast acrylic sheet are all fine. Expect a few percent
of flat loss plus a small per-channel tilt. Calibrate it out: read a steady
light source with and without the window, keep the per-channel ratio, apply
it in software. Mount the window parallel to the board and close to the
sensor so it doesn't narrow the field of view. Look up the transmission curve
of whatever sheet you actually buy rather than trusting the material name.

For the MLX90614 you need something transparent at 8 to 14 microns, which
rules out glass and acrylic entirely. Thin polyethylene is the cheap answer.
Edmund Optics sells it cut-to-size as an
[IR Material Window](https://www.edmundoptics.com/p/12quot-x-12quot-translucent-ir-material-window/2595/),
a 0.38 mm milky polymer film they spec for 8 to 14 microns with minimal
absorption. Ordinary LDPE bag film also passes LWIR but is thinner and tears.
Silicon, germanium or zinc selenide windows are the proper optical version
and priced accordingly. Any film attenuates the leaf's signal and adds its own
emission at the film's temperature. If the film sits at ambient and the loss
is constant, the MLX90614's programmable emissivity value (it's an EEPROM
setting, see the Melexis datasheet) can take up the loss as a single
correction. Check it against a known target afterwards; the ice-water slurry
at the end of these notes works. Keep the film taut and clean. A sagging or
dusty film just reads as a slightly different scene temperature, with no
error flag to tell you.

For the SHTC3, a PTFE membrane over the port. Adhesive-backed ePTFE vent
patches sold for enclosure vents and microphone ports work. Sensirion makes a
filter cap, the
[SF2](https://my.element14.com/sensirion/sf2/filter-cap-ip67-humidity-temp/dp/1892485),
for their SHT2x and SHT4x footprints; it doesn't fit the SHTC3 but it shows
what you're aiming for: a 0.13 mm membrane with 1.5 micron pores welded over
a cavity kept as small as possible, IP67, with the small cavity there
specifically to keep the hit on humidity response time minimal. A membrane
doesn't change the RH or temperature the sensor settles to, it only slows how
fast it follows a change. Keep the air volume under it tiny and the membrane
area as large as the part allows. For a long install I'd call this mandatory
anyway, because it also keeps dust and salt off the element and doubles as
insurance against coating overspray.

### Hoods

A printed hood or skirt in front of a sensor keeps rain and drips off without
putting anything in the light path at all, as long as it stays out of the
field of view. The AS7341 and VEML7700 are wide-angle; check the FOV of the
MLX90614 variant on the board before sizing its opening. This works well for
apertures that already point down or sideways. Bank B looks up at the leaf
underside from below, so it wants a drip lip more than a roof. Bank C's 45
degree arm can take a short roof. Bank A faces the sky and can't be hooded
without shading it, so bank A is the one that most needs a window.

### A sealed box

The full outdoor-instrument version: boards (coated with masking, or not)
inside a gasketed box, each sensor behind its window set into the lid, an
ePTFE vent plug so the box equalises pressure without breathing humid air in
and out, and a desiccant pack to keep internal RH down. That is what stops dew
forming on the inside of the windows. One catch: the SHTC3 then measures box
air, not outside air, unless its membrane is the box wall. Either mount bank
C so the SHTC3 port and membrane face out through the lid, or accept that it
reports enclosure RH, which is still useful as a "the optics are fogged"
signal.

### Things that don't work

Anything applied to the sensing surface itself: coating, nano-coatings,
hydrophobic sprays, clear tape left in place. Hydrophobic treatment on the
outside of a window is fine and helps droplets roll off. On the sensor, no.

## How the bare sensors hold up outdoors

None of them die from humid air. The failure modes are contamination and
drift. Roughly from toughest to most delicate:

The MLX90614 is a hermetically sealed metal can with a silicon window,
properly outdoor-grade. Dirt or dew on the window skews readings until it's
cleaned or dries; nothing permanent.

The VEML7700 and AS7341 aren't actually open. The die sits under clear mold
compound (VEML) or a glass window (AS7341), so humidity affects them like any
plastic IC. The outdoor failure is optical: dust, pollen and droplets scatter
and attenuate light, and the spectral channels skew before brightness
obviously drops. Plan on cleaning the windows now and then. Bank A faces the
sky and weathers fastest; years of direct sun can slightly yellow the VEML's
clear epoxy.

The SHTC3 is the only genuinely open element. It survives outdoors but
drifts. Long periods above about 80% RH cause a reversible offset creep,
recoverable with Sensirion's reconditioning procedure (bake around 100 °C for
10 hours, then 24 hours rehydrating in humid air). Dust, salt and VOC
contamination cause slower one-way drift. Hence the membrane.

## IP ratings

Nobody can put an IP rating on these boards. IP ratings certify enclosures,
not components, so the question is never "is the board IP67" but which parts
tolerate outdoor air and what the coating has to avoid, which is what the
rest of this covers.

## Box-level things that bite

Condensation cycles fog every optical window at dawn and quietly skew the
MLX90614, because water absorbs long-wave IR and a fogged window reads closer
to droplet temperature, with no error flag. Design around dew: hoods and
skirts, apertures angled down where you can, and treat data as suspect
whenever the SHTC3 reads pegged RH. That reading is a free "optics are
fogged" signal.

Vented boxes collect spiders and ants reliably. Fine mesh on every vent.

Bare-PCB corrosion and condensation across I2C traces show up as flaky-bus
behaviour, intermittent NACKs. That is the thing the conformal coating is
actually for.

## Checking nothing broke, and what that check can't tell you

The functional tester in `sensortest/` proves communication, power rails,
switch isolation and checksum-clean data after coating. It would catch gross
optical damage, say a fogged or coated window knocking counts down 30%. It
does not verify calibration. Percent-level accuracy shifts are invisible
against an uncontrolled room that varies by more than that.

If you ever need cheap percent-level references:

- Humidity: saturated salt solutions in a sealed container. NaCl gives about
  75.3% RH, MgCl₂ about 33%, both good to roughly 1 to 2%.
- IR temperature: a stirred ice-water slurry viewed up close is a 0 °C
  blackbody for practical purposes (water emissivity about 0.96).
- Light is the hard one without a real reference meter. A fixed LED at
  constant current in a dark fixture repeats to about a percent, but only if
  its temperature is also held steady.
