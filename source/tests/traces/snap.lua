local frames = 0
emu.register_frame_done(function()
  frames = frames + 1
  if frames == 300 then
    manager.machine.video:snapshot()
    manager.machine:exit()
  end
end)
