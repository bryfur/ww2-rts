/* Ours, not musl's: the cube root of a float through the one for doubles, which is exact enough to round the same way everywhere. */
double cbrt(double);
float cbrtf(float x) { return (float)cbrt(x); }
