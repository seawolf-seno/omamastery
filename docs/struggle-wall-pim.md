# Struggle wall: what pim and pim-server need

OmaMastery's Struggles tab (README, "Struggle wall") shows each class's
anonymous posts. Students should post from pim, the school messenger, because
it's already open on their laptops. That side isn't built yet. This is what
`../pim` and `../pim-server` need, written here because OmaMastery's sessions
change only this repo. Build it in those repos' own sessions.

## What a student sees

- In a class room (or on the class in the buddy list), a **Stuck?** button
  opens one text box: "What are you stuck on? Your teacher won't see your name."
- Send closes it and says: "Sent anonymously. For anything serious, message
  your teacher or counselor directly." It doesn't show other students' posts.
- It works at any time, during class or not, unlike class chat.

## pim-server: `mod_pim_struggles`

A component at `struggles.<domain>`, with its pure logic in
`server/modules/pim_struggles.lib.lua` and plain `lua5.4` tests, like the
other modules.

1. **Accept** a message to `struggles.<domain>` carrying
   `<struggle xmlns="urn:pacos:pim:struggle" class="CLASS-ID"/>` and a body,
   only from a student in that class (`school.json`, via `pim_school`). Refuse
   anything else, with the same error for every refusal.
2. **Clean** the text: one line, at most 500 characters.
3. **Limit**: for example, 5 posts per student per class per hour. Keep the
   counter in memory only, keyed by a hash of the login with a key that's
   made fresh at each restart, and never write it down.
4. **Forward** to the class's teacher (`teacher` in `school.json`) as a
   message **from `struggles.<domain>`**, not from the student:
   `<struggle xmlns="urn:pacos:pim:struggle" class="CLASS-ID" at="2026-12-14T09:41:00-08:00"/>`
   plus the body. It's queued for the teacher like any offline message.
5. **Never** put the sender in the forwarded message, in a log line or in
   command output: no names and no post text in logs, counts only (pim-server's
   own rule).

**For leadership to decide** (`docs/policy.md` says every message is archived
for safety). Should struggle posts go into the safety archive with the sender,
readable only by the archive readers? If yes, the teacher still can't see who
wrote a post, but an archive reader could find a student whose post raised a
safety concern, through the policy's normal process. If no, posts really are
anonymous to everyone, and a worrying post can only be answered in class or
school-wide. Tell students which one is true. The text box's wording above
assumes "no". Either way, the archive still "feeds no AI".

## pim (the teacher's laptop)

When a message from `struggles.<domain>` with a `<struggle>` element arrives,
pim runs:

```sh
omamastery struggles CLASS-ID --add - --at 2026-12-14T09:41:00-08:00
```

with the body on stdin, so the text never appears in a process list. OmaMastery
finds the class by folder name, or by `pim = "CLASS-ID"` in its `class.toml`.
pim doesn't show these as chat messages. If OmaMastery isn't installed, it
keeps them until it is.

## OmaMastery's side (done)

- `struggles.md` per class, owner-only, no names. The Struggles tab, the
  6:30 weekday summary, and "Read these yourself" for posts that may be about
  more than schoolwork.
- A real class's posts reach an AI agent only with
  `struggles_ai_real_classes = true` in the school-wide
  `/etc/omamastery/connect.toml`. Posts that need the teacher never do.
- Tested on made-up posts only.

## Checks before students use it

- Fictional accounts only, end to end, as pim-server's live tests do: a
  student posts, the teacher's OmaMastery shows it, and the server's logs and
  the forwarded message hold no login.
- A student outside the class is refused, and so is the 6th post in an hour.
- Families and students are told how the wall works and who can see what.
