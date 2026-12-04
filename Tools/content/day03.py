"""Day 3 authoring source: When the Driver Steps Down. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). The arrays, Krishna leaving the car with the discus, Bhishma's welcome,
Arjuna holding him at the tenth step and Arjuna's attack afterwards are from the Bhishma Parva and are only paraphrased.
Ila's listening for the call, Kanu's standard and the evening question are inventions (INV.D03.Call).
This is the third-day incident (the discus). The ninth-day incident (the whip) is a separate chapter and is not merged with it.
"""
CHAPTER = {
    "id": "D03", "order": 30, "day": 3, "titleKey": "D03.Title", "timeBlock": "dawn-to-dusk", "perspective": "arjuna",
    "map": "Kurukshetra_PandavaCamp+Field_Centre (the open ground before Bhishma's car)", "lighting": "D03_Clear_to_Dusk",
    "uniqueRule": "The companion call goes unanswered: Krishna has left the driving seat.",
    "startBeat": "D03.Open", "next": "D04", "entersWith": ["Fixed.D02.KalingaKingFalls"],
    "sourceLedger": ["BhP.D03.Arrays", "BhP.D03.Discus", "INV.D03.Call"],
    "beats": [
 {"id":"D03.Open","objective":"D03.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D03.Start","fallback":"D03.Open.Fallback","completions":[
   {"id":"heard_ila","next":"D03.Palm","writes":{"facts":["D03.Spoke.Ila"]}},
   {"id":"walked_past","optional":True,"next":"D03.Palm","writes":{}}]},
 {"id":"D03.Palm","objective":"D03.Palm.Obj","verbs":["call.alongside","call.hold","brace","evade"],"saveAnchor":"D03.Palm","skip":"held_struggling","skipSummary":"D03.Palm.Skip","completions":[
   {"id":"held_clean","next":"D03.Down","writes":{"facts":["D03.Found.Left","D03.Arrows.Clean"]}},
   {"id":"held_struggling","next":"D03.Down","writes":{"facts":["D03.Found.Left"]}}]},
 {"id":"D03.Down","objective":"D03.Down.Obj","verbs":["call","dismount","run","speak"],"saveAnchor":"D03.Down","fallback":"D03.Down.Fallback",
  "fixedFacts":["Fixed.D03.KrishnaAdvancesOnBhishma","Fixed.D03.ArjunaRestrainsKrishna"],"completions":[
   {"id":"spoke_first","next":"D03.Return","writes":{"set":{"D03.Pledge":"spoke_first"},"promises":[{"id":"Promise.Fight","op":"accept","knownBy":["krishna","bhishma"]}]}},
   {"id":"held_him_first","next":"D03.Return","writes":{"set":{"D03.Pledge":"held_him_first"},"promises":[{"id":"Promise.Fight","op":"accept","knownBy":["krishna","bhishma"]}]}}]},
 {"id":"D03.Return","objective":"D03.Return.Obj","verbs":["walk","call","loose"],"saveAnchor":"D03.Return","fallback":"D03.Return.Fallback","completions":[
   {"id":"fought","next":"D03.Close","writes":{"facts":["D03.Call.Answered","D03.Fought.InEarnest"]}}]},
 {"id":"D03.Close","objective":"D03.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D03.End","completions":[
   {"id":"told_both","next":"@end","writes":{"facts":["D03.Roll.Answered"],"set":{"D03.RollAnswer":"both"}}},
   {"id":"told_own","next":"@end","writes":{"facts":["D03.Roll.Answered"],"set":{"D03.RollAnswer":"own"}}},
   {"id":"silent","next":"@end","writes":{"set":{"D03.RollAnswer":"silent"}}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D03.Open',[
 ('D03.Open.Ila.Named','ila',"Hari is in the roll by his name. His mother cannot read, so I read it to her twice."),
 ('D03.Open.Ila.Cloth','ila',"I wrote Hari down from the cloth. It is a thin way to be written."),
 ('D03.Open.Ila.Silent','ila',"Hari's line still says 'not seen'. I have kept the pen wet for it."),
 ('D03.Open.Ila.Stayed','ila',"Kanu slept sitting up with the pole across his knees. He would not give it to anyone to hold."),
 ('D03.Open.Ila.Home','ila',"The left has no horse today. They have tied a yellow waistcloth to a spear, and Kanu is carrying that."),
 ('D03.Open.Ila.01','ila',"Every morning I hear you call and him answer. 'Alongside.' 'Hold here.' I could set the water clock by it."),
 ('D03.Open.Arjuna.01','arjuna',"He has not missed one."),
 ('D03.Open.Ila.02','ila',"No. That is why I listen for it."),
 ('D03.Open.Ila.03','ila',"The palm tree is out in front of their line this morning. When the palm comes forward, my roll gets long."),
 ('D03.Open.Krishna.01','krishna',"The array is a half moon today. You and I are one horn of it. Come up."),
])
add('D03.Palm',[
 ('D03.Palm.Krishna.01','krishna',"They have drawn up as a great bird, with Bhishma at the beak. We answer with a half moon. Bhima holds the other horn.",'paraphrase','Bhishma Parva, third day: the Garuda and half-moon arrays'),
 ('D03.Palm.Krishna.02','krishna',"The left is yours to find. Call it, and I will take you there."),
 ('D03.Palm.Krishna.Along','krishna',"Alongside."),
 ('D03.Palm.Kanu.Stayed','kanu',"Two short, one long. I was late on the long one. They came anyway."),
 ('D03.Palm.Kanu.Home','kanu',"It is only a waistcloth. But it is yellow, and I am holding it high."),
 ('D03.Palm.Arjuna.01','arjuna',"The palm. He is coming straight down the middle."),
 ('D03.Palm.Krishna.03','krishna',"Then tell me where you want to stand."),
 ('D03.Palm.Krishna.Hold','krishna',"Holding."),
 ('D03.Palm.Krishna.04','krishna',"His arrows are coming for the car and not for you. He is being kind. Do not mistake it for being slow."),
 ('D03.Palm.Krishna.Clean','krishna',"You kept your feet. And every arrow you sent back was a greeting."),
 ('D03.Palm.Krishna.Rough','krishna',"You are on your feet, and that is all you are. Every arrow you sent back was a greeting."),
 ('D03.Palm.Arjuna.02','arjuna',"He is my grandfather."),
 ('D03.Palm.Krishna.05','krishna',"He is cutting your left to pieces while you greet him.",'paraphrase','Bhishma Parva, third day: Arjuna fights Bhishma mildly while the host breaks'),
 ('D03.Palm.Skip','',"Bhishma's car comes down the centre under the palm standard. Arjuna keeps his feet under the arrows but shoots without heart, and the Pandava left begins to break."),
])
add('D03.Down',[
 ('D03.Down.Arjuna.01','arjuna',"The left is going. Take us around."),
 ('D03.Down.Arjuna.02','arjuna',"Krishna?"),
 ('D03.Down.Arjuna.03','arjuna',"The reins are tied off on the rail."),
 ('D03.Down.Arjuna.04','arjuna',"He is on the ground. He said he would carry nothing in this war, and there is a wheel of edges in his hand.",'paraphrase','Bhishma Parva, third day: Krishna leaves the car with the discus'),
 ('D03.Down.Bhishma.01','bhishma',"Come, then, lord of all this. Strike me down from this car. I could be given no greater honour in the three worlds.",'paraphrase','Bhishma Parva, third day: Bhishma welcomes Krishna'),
 ('D03.Down.Arjuna.Spoke','arjuna',"Stop. I will fight him. On my sons and my brothers, I will fight him as I would a stranger. Do not break your word to keep mine for me."),
 ('D03.Down.Krishna.Spoke','krishna',"You said as much on the first morning."),
 ('D03.Down.Arjuna.Held','arjuna',"I have you. I am not letting go. I will fight him. I swear it on my sons and my brothers."),
 ('D03.Down.Krishna.Stop','krishna',"Ten steps. You let me walk ten steps toward breaking my word before your feet remembered yours.",'paraphrase','Bhishma Parva, third day: Arjuna stops Krishna at the tenth step'),
 ('D03.Down.Krishna.Promise','krishna',"I promised to hold the reins and carry no weapon. You promised to fight. For three days I have kept mine, with you standing behind me keeping neither."),
 ('D03.Down.Arjuna.Promise','arjuna',"Then hold me to mine, and I will hold you to yours. Come back to the car."),
 ('D03.Down.Krishna.Back','krishna',"Walk beside me, then. Not behind."),
])
add('D03.Return',[
 ('D03.Return.Krishna.01','krishna',"Now. Ask me for something."),
 ('D03.Return.Krishna.02','krishna',"Around."),
 ('D03.Return.Krishna.03','krishna',"Their line is folding back on itself. They will be glad of the sunset today.",'paraphrase','Bhishma Parva, third day: Arjuna breaks the Kaurava host and the armies withdraw at dusk'),
 ('D03.Return.Arjuna.01','arjuna',"I did not look at his face. I looked at the palm."),
 ('D03.Return.Krishna.04','krishna',"That will do for the third day."),
])
add('D03.Close',[
 ('D03.Close.Ila.01','ila',"The runners say the dark one got down from the car with a wheel of fire in his hand. The runners say many things."),
 ('D03.Close.Ila.02','ila',"I did not hear the call this afternoon. For a while there was no call at all. What do I write?"),
 ('D03.Close.Ila.Both','ila',"Both, then. One line each. Neither of you gets the bigger letters."),
 ('D03.Close.Ila.Own','ila',"That is a hard line to give a scribe about yourself. I will write it small, where you can find it."),
 ('D03.Close.Ila.Silent','ila',"The car held. All right. Kanu saw more than that, and Kanu talks."),
 ('D03.Close.Ila.03','ila',"He answered you on the way in. I heard it from here. I have put the clock back."),
])

STRINGS = {
 'D03.Title': 'When the Driver Steps Down', 'D03.Rule': CHAPTER["uniqueRule"],
 'D03.Open.Obj':'Find Ila at the rope line before you ride','D03.Open.Fallback':'She is at the rope with the bells, as she is every morning',
 'D03.Palm.Obj':'Ride out on the horn of the half moon','D03.Palm.Obj.Stand':'Stand before the palm standard',
 'D03.Down.Obj':'Call Krishna','D03.Down.Fallback':'The call has been answered every time for three days. Call again, then look at the driver\'s place',
 'D03.Down.Obj.Run':'Reach him before he reaches Bhishma','D03.Down.Fallback.Run':'He is walking toward the white car under the palm. Run',
 'D03.Return.Obj':'Walk back to the car beside him','D03.Return.Fallback':'Stay level with him. Neither of you leads',
 'D03.Return.Obj.Call':'Call Krishna','D03.Return.Obj.Loose':'Loose in earnest',
 'D03.Close.Obj':'Return to the rope line',
 'D03.Down.Choice.Spoke':'Call out your promise before you touch him.','D03.Down.Choice.Spoke.Note':'He hears it while he is still walking.',
 'D03.Down.Choice.Held':'Take hold of him and say nothing until he stops.','D03.Down.Choice.Held.Note':'He drags you with him.',
 'D03.Close.Choice.Both':'He stepped down. I ran after him and held him. Write both.','D03.Close.Choice.Own':'Write that I did not fight until he made me.','D03.Close.Choice.Silent':'Write that the car held.',
 'Person.Kanu.Standard':'Kanu, who holds the left',
}
STRINGS.update({k: v for k, v in [(r[0], r[3]) for r in LINES if r[0].endswith('.Skip')]})
LINES = [r for r in LINES if not r[0].endswith('.Skip')]

LEDGER = [
    ("BhP.D03.Arrays", "fixed", "On the third day the Kaurava host forms the Garuda array and the Pandava host the half-moon.", "Bhishma Parva (Ganguli), third day's battle", False),
    ("INV.D03.Call", "invention", "Ila listening for the call, Kanu's standard on the third day, the knotted reins and the evening question are original to this game.", "Original", True),
]
PEOPLE = []
