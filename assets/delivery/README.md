# MindControl asset delivery

The workflow stages SHA-256 pinned archives from GitHub (existing Actions artifacts or an unpublished draft release), checks size/ZIP integrity on the hosted runner, and verifies the same SHA-256 again on the MSI before installing.

- Keep the `mindcontrol-asset-inbox` release **unpublished**. Upload approved ZIPs to its draft; never publish it unless the assets are intended to be public.
- Add the filename, exact SHA-256, size in bytes, and optional required ZIP entries to `manifest.json`. For an existing GitHub Actions artifact use `source: artifact` and `artifact_id`; otherwise use `source: draft_release`.
- Push to main or run the Asset Delivery workflow manually. The scheduled check also discovers pending uploads. Delivery is serialized and uses the existing MSI runner; it never cancels an active build.
- The shop-sign pack is installed at `D:\3D\MindControl_Shop_Signs.zip` for the existing Unreal importer. Other packs are kept in `D:\3D\MindControl-AssetInbox\packs`. Previous versions are backed up before replacement.
- The probe is the existing native 512 sign artifact, not a substitute for the revised seven-sign pack.
- Future APK builds import the installed shop-sign pack. Delivery alone does not import or build the APK.
- This repository is public; GitHub Actions artifacts and committed content are not a private storage boundary. Only use this pipeline for game assets approved for this repository. A draft release is not publicly listed, but the staged workflow artifact may be accessible to authenticated users with repository read access.

The ChatGPT GitHub connection can commit scripts/manifests and reference artifacts already on GitHub. It does not expose a direct binary upload action from the chat filesystem. To place a chat-generated ZIP in the inbox, upload it in the GitHub draft-release editor or use authenticated GitHub CLI `gh release upload mindcontrol-asset-inbox <file> --repo 82gtstang/MindControl` (if the CLI can find the draft). No copying onto the MSI is required after upload.

Delivery receipts are written into the draft inbox only after the MSI confirms the hash and installation. Scheduled polls skip hashes already delivered. To explicitly restore a prior pack, remove its corresponding delivered receipt and run the workflow again.
