hl.monitor({ output = "", mode = "3840x2160@60", position = "0x0", scale = "1.25" })
hl.config({
  animations = { enabled = false },
  general = { border_size = 2, gaps_in = 5, gaps_out = 5 },
  decoration = { rounding = 0 },
  misc = { disable_hyprland_logo = true, disable_splash_rendering = true, background_color = "rgb(ff00ff)",
           enable_anr_dialog = false },
  ecosystem = { no_donation_nag = true, no_update_news = true },
  xwayland = { enabled = false },
})
