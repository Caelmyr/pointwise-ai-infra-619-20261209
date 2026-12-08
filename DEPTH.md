# Reuse and dispatch

A first-fit request is about one contiguous interval starting at an aligned offset. Separate holes with enough aggregate free blocks cannot jointly serve the request. All intervals are half-open. Adjacent free extents support placement across their common boundary when both have been released.

A visible view may be a slice of another view. The end of a handle closes that name only; ending the original handle cannot return the backing extent early. Reuse of a name is independent of the survival of a previous incarnation's views. A spill means there is no valid new local handle, so downstream reads through that handle must fail even when the request itself was syntactically valid.
