The robot has very limited resources: only 2 IR sensors which are quite far apart, and 32Kb of memory, so I had to be crative with the logic.

I can't make it learn the track, which would also be cheating for this competition, but I need to make it remember turns and mechanically figure out a pattern from the frequency of turns the robot takes.

This frequency logic is necessary for 2 reasons: which way the next turn is likely to be, and when it is safe to switch to SPRINT mode.

The robot doesn't have to just finish the track, it has the be the first that finishes the track, which means it has to be fast while also being capable of taking both continuous and sharp turns.

For this, I implemented a time-based trigger: if no turns have been detected for a few hundred miliseconds, this means the bot is on a straight patch, so sprint. The extra lines for printing on the visual matrix are just for live debugging
