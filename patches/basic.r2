# MW3 BLES01431 1.24 default.elf (Spec Ops / campaign) - apply with:
#   r2 -w -q -i mw3_specops_patches.r2 default.elf
# God mode: G_Damage, human-player branch, always "return 0"
wx 60000000 @ 0x13fc88
# Unlimited ammo: PM_WeaponUseAmmo returns immediately
wx 4e800020 @ 0x2bada4
# Rapid fire: always take the rate-of-fire path, divide delay by 0.3 (3.33x)
wx 60000000 @ 0x2b0c24
wx c023d3bc @ 0x2b0c3c
# All weapons full auto: shot counter stays 0 (was +1), and no 200 ms burst cooldown
wx 38800000 @ 0x2b7468
wx 48000078 @ 0x2b0d30
# No recoil: kick scale = 0
wx efdef028 @ 0x2befc4
# Turrets: any player may use a sentry, no slope limit, no base clearance check
wx 48000024 @ 0x1a5e14
wx 48000010 @ 0x308874
wx 4800000c @ 0x308990
