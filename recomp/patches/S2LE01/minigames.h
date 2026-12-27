/* PokePark 2's four attractions, as AttractionMenuRes.dac's rules say. */
static const struct {
    int at, hold, use;
} kMinigames[] = {
    {1, HOLD_SIDEWAYS, USE_POINTER},          /* Cake Contraption: point, A shoots */
    {2, HOLD_UPRIGHT, USE_DANCE},             /* Dance Inferno: held upright, each move's key (hle_dance.c) */
    {3, HOLD_SIDEWAYS, USE_SHAKE | USE_ANY_WAY}, /* Power Bash: swing, A drops a bomb through the floor */
    {4, HOLD_SIDEWAYS, USE_STEER | USE_PITCH}, /* Flight of Fancy: tilted, 2 flies faster */
};

/* How far out the pointer goes. This game drops it from the very edge of the
 * screen on, whichever edge (1, tried in Cake Contraption 2026-12-26): the
 * cursor then stays where it was, and aiming a little too high did nothing
 * until aimed lower again. At 0.97 it still follows along the edge. */
#define POINTER_X_LIMIT 0.97f
#define POINTER_Y_LIMIT 0.97f
