# Safety and recovery

This is a file-level enhancement, not a firmware flashing procedure. The installer does not write to raw `/dev/mtd*` partitions, erase NAND, replace the bootloader or install a new kernel. You do not need a complete NAND dump to follow this guide.

There are nevertheless persistent writes. The installer copies files to the writable UBIFS volume and replaces a startup hook. Samsung's DVD and Blu-ray setters save configuration to internal storage. A power failure, wrong firmware version, bad startup file, incompatible runtime patch or interrupted write could cause malfunction or loss of access. A RAM patch can also crash the running application. Do not describe the procedure as risk-free.

The installer checks the running firmware executable hash, kernel, startup hook hash and available space. Before changing the hook, it copies the original hook and relevant configuration files into `/mnt/ubi_boot/var/local/bdjm51_baseline_backup/`. These small file backups are the relevant first-line recovery materials. If you have root access, keep a private off-device copy as well; a backup on the same flash is not protection against flash failure. Full raw NAND backup and physical restoration are advanced repair topics, outside this installation.

## If installation stops

Read `BDJM51_INSTALL_RESULT.TXT` on the USB. Do not force the installer past a compatibility error or remove the existing-installation guard. A partial installation may leave files and backups even if the startup hook is unchanged. Ask a maintainer before attempting another installation. Preserve the USB logs privately.

## Restore normal startup

If Linux root access is still available and no custom application is active, the installed rollback script restores the original startup hook from its saved copy:

```sh
/bin/sh /mnt/ubi_boot/var/local/bdjm51_baseline_backup/rollback.sh
```

Restart normally afterward. The RAM modifications disappear when the application is restarted or the player cold boots, and the restored hook no longer reapplies them. The rollback script does **not** remove all installed files, restore the saved DVD/Blu-ray regions, reset passwords or implement full physical flash recovery. It is not a complete uninstaller. Do not overwrite the entire configuration with a copy from another player.

No routine step here requires a factory reset, firmware upgrade, raw NAND write or optical service command.
