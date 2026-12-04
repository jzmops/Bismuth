# Eclipse API table

`events.hpp` here is based on Eclipse Menu's public API header, `include/events.hpp`
from <https://git.eclipse.menu/EclipseMenu/EclipseMenu>, and keeps the same table
layout and event type so Eclipse accepts it at runtime. Entries the mod never
calls are opaque function pointers, which also keeps the file independent of
newer Geode headers.

Eclipse Menu is licensed under the Eclipse Public License 2.0, and this file is
distributed under the same licence: <https://www.eclipse.org/legal/epl-2.0/>.
The rest of Fake FPS is not covered by it; this folder is the only derived part.

The table is here so Fake FPS can add a tab and toggle to Eclipse's menu without
declaring Eclipse as a dependency. Eclipse publishes the table through a Geode
event at runtime, so if Eclipse is not installed the table stays empty and the
integration quietly does nothing.
