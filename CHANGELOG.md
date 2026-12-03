# Changelog

## 0.0.1-Testing

- Added SQLite schema migrations and persistent Contacts.
- Added local Call History records and Messages demo entries for testing.
- Added a saved 12/24-hour Home clock preference.
- Added a database smoke test and an x86-64 Linux tar package.

### Known limits

- Call History and Messages are local simulations; they do not place calls or send/receive SMS.
- Maps and Music remain previews and do not connect to real services or audio devices.
- Settings currently contains the clock preference only.
- The Linux tar package uses Qt runtime libraries installed on the target system.
