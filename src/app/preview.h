#pragma once

// One frame of made-up weather (a WMO code) as a PNG, for screenshots and testing. Returns whether it was written.
int preview_write(const char *file, double hour, int code, const char *scene);
