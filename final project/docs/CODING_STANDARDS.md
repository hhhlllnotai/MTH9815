# C++ engineering standards

Use the supplied SOA contracts. Keep business state in services, transport in connectors and inter-service dispatch in listeners. Construct listeners before starting input and keep them alive throughout synchronous dispatch. Copy events before reentrant inquiry callbacks.

Own descriptors with move-only RAII objects. Check system calls, handle partial TCP writes and buffer until a newline. Bound UDP batches, check sequence numbers and suppress duplicates. Treat timeouts as errors. Do not assume a successful send proves receipt.

Keep price generation in integer ticks. Convert at the service boundary and reject off-grid output. Use signed face for positions, unsigned economic sizes expressed as positive quantities, and explicitly document PV01 units. Avoid accidental map insertion during reads. Test both positive and negative exposure and compare saved results with an independent calculation.
