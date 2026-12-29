# Local mock events

The event schedule lives in `src/mock/mock_bus.blood`. Settings → Advanced starts and stops it. The timer delivers one action every 2.5 seconds through the same desktop event queue used by controls. A generation counter invalidates scheduled actions when the bus is stopped. The setting is restored from SQLite.

The eight-step cycle starts typing, inserts a message, stops typing, edits the simulated message, changes presence, records simulated voice activity, makes a sample server available and removes the simulated message. All operations use local state and SQLite. A user send immediately writes a separate local message and refreshes the active timeline.

A future gateway can supply typed events to an application-level queue. The simulated scheduling and fixture event handlers are development tools. See [Architecture](ARQUITECTURA.md).
