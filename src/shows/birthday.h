// The birthday show's roasts, exposed for the tests (tests/show_test.cpp).
#pragma once

// The text for the birthday show's next roast slot, moving the order on. Roasts take turns
// between today's birthday people ("people" in the today file); a phone message takes every
// third slot. With nobody's birthday today, it's the next joke. Valid until the next call.
const char *nextRoast();
