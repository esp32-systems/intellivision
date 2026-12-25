local dbg = manager.machine.debugger
dbg:command('trace mtrace.txt,maincpu,noloop,{tracelog "R0=%04X R1=%04X R2=%04X R3=%04X R4=%04X R5=%04X R6=%04X ",r0,r1,r2,r3,r4,r5,r6}')
dbg:command('go')
local frames = 0
emu.register_frame_done(function()
  frames = frames + 1
  if frames == 200 then manager.machine:exit() end
end)
