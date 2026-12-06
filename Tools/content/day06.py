"""Day 6 authoring source: Where Bhima Went. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Bhima leaving his car to enter the Kaurava host on foot with his mace,
Dhrishtadyumna finding the empty car and the driver Visoka, Visoka's answer that he was told to wait, and Dhrishtadyumna
following and finding Bhima alive are from the Bhishma Parva and are only paraphrased. The traces, Visoka's fear, the two
accounts of the order and what is written of it are inventions (INV.D06.Traces).
"""
CHAPTER = {
    "id": "D06", "order": 60, "day": 6, "titleKey": "D06.Title", "timeBlock": "midday-to-dusk", "perspective": "dhrishtadyumna",
    "map": "Kurukshetra_Field_Crossing", "lighting": "D06_Dust_to_Dusk",
    "uniqueRule": "Follow material traces while keeping a frightened companion beside you.",
    "startBeat": "D06.Open", "next": "D07", "entersWith": [],
    "sourceLedger": ["BhP.D06.Visoka", "INV.D06.Traces"],
    "beats": [
 {"id":"D06.Open","objective":"D06.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D06.Start","fallback":"D06.Open.Fallback","completions":[
   {"id":"arrived","next":"D06.Turn","writes":{}}]},
 {"id":"D06.Turn","objective":"D06.Turn.Obj","verbs":["walk","read","speak"],"saveAnchor":"D06.Turn","fallback":"D06.Turn.Fallback","completions":[
   {"id":"believed_driver","next":"D06.Close","writes":{"set":{"D06.Account":"believed_driver"}}},
   {"id":"believed_bhima","next":"D06.Close","writes":{"set":{"D06.Account":"believed_bhima"}}}]},
 {"id":"D06.Close","objective":"D06.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D06.End","fixedFacts":["Fixed.D06.BhimaFoundAlive"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D06.Open',[
 ('D06.Open.Dhrishta.01','dhrishtadyumna',"Bhima's car. The horses are standing, the reins are tied off, and there is nobody in it."),
 ('D06.Open.Visoka.01','visoka',"Lord. Do not ask me where he is as if I had put him somewhere."),
 ('D06.Open.Dhrishta.02','dhrishtadyumna',"You are Visoka. You have driven him since he was a boy. Where is he?"),
 ('D06.Open.Visoka.02','visoka',"He stepped down with the mace and went in there, on foot, into their whole host. He said: wait here a moment.", 'paraphrase', 'Bhishma Parva, sixth day'),
 ('D06.Open.Visoka.03','visoka',"That was the length of a meal ago. I have not moved the car a hand's breadth."),
 ('D06.Open.Dhrishta.03','dhrishtadyumna',"Then we go where he went. You know what he breaks and how. You will read it for me."),
 ('D06.Open.Visoka.04','visoka',"I am a driver, lord. I have never once walked into that."),
 ('D06.Open.Dhrishta.04','dhrishtadyumna',"Walk beside me, then, and not behind. I will not go faster than you can."),
])
add('D06.Turn',[
 ('D06.Turn.Visoka.Wait','visoka',"Lord! Not so far ahead. I cannot read the ground and watch my own back."),
 ('D06.Turn.Dhrishta.Wait','dhrishtadyumna',"I am here. Come up beside me."),
 ('D06.Turn.Trace1.Dhrishta','dhrishtadyumna',"A car, turned over. The pole is snapped clean across."),
 ('D06.Turn.Trace1.Visoka','visoka',"Not snapped. Struck. Look at the wood: one blow, from above, by someone standing on the ground. That is his."),
 ('D06.Turn.Trace2.Dhrishta','dhrishtadyumna',"An elephant, down on its knees. No arrow in it anywhere."),
 ('D06.Turn.Trace2.Visoka','visoka',"He goes for the forehead, between the two bosses. He told me once it is the only kind place to strike them."),
 ('D06.Turn.Trace3.Dhrishta','dhrishtadyumna',"A strip of red cloth on a broken spear. This is not theirs."),
 ('D06.Turn.Trace3.Visoka','visoka',"It is his sash. I tied it on him this morning. He has torn it off to bind something. He is hurt, lord."),
 ('D06.Turn.Dhrishta.Near','dhrishtadyumna',"Hurt men bind wounds. Dead men do not. Keep walking."),
 ('D06.Turn.Bhima.01','bhima',"Dhrishtadyumna. You took your time. I have been leaning on this mace so long that it has taken root."),
 ('D06.Turn.Dhrishta.Found','dhrishtadyumna',"You went into eleven of their divisions on foot. Your driver has aged a year at the crossing."),
 ('D06.Turn.Bhima.02','bhima',"Visoka? I told him to bring the car round behind me. He did not come. I thought he had been killed."),
 ('D06.Turn.Visoka.05','visoka',"You said: wait here a moment. Those were the words. I have said them over to myself the whole day."),
 ('D06.Turn.Bhima.03','bhima',"I do not remember saying that. I remember that I looked round for the car and it was not there."),
 ('D06.Turn.Dhrishta.Driver','dhrishtadyumna',"He waited where he was told. It will be written so: the driver kept his post, and the order was to wait."),
 ('D06.Turn.Bhima.Driver','bhima',"Then write that I was a fool with my mouth. It will not be the first time it is true."),
 ('D06.Turn.Visoka.Driver','visoka',"Lord. Thank you. I can pick up the reins again."),
 ('D06.Turn.Dhrishta.Bhima','dhrishtadyumna',"He was in the middle of them and you were not. It will be written so: the car was called for, and did not come."),
 ('D06.Turn.Visoka.Bhima','visoka',"Then it is written. I will still drive him tomorrow. Nobody else knows how he leans."),
 ('D06.Turn.Bhima.Bhima','bhima',"Visoka. I did not ask him to write it. Get me to the car."),
])
add('D06.Close',[
 ('D06.Close.Ila.01','ila',"The sixth evening. Bhima: living. I need one line under it for how he came to be alone."),
 ('D06.Close.Ila.Driver','ila',"'The order was to wait, and the driver waited.' Good. A man can carry that home."),
 ('D06.Close.Ila.Bhima','ila',"'The car was called for and did not come.' I will write it. Visoka's children will be able to read, one day."),
 ('D06.Close.Dhrishta.01','dhrishtadyumna',"Both of them heard the same morning. I had to choose which hearing goes on the roll."),
 ('D06.Close.Ila.02','ila',"That is all a roll is, lord. Go and sleep. Tomorrow is the seventh."),
])

STRINGS = {
 'D06.Title': 'Where Bhima Went', 'D06.Rule': CHAPTER["uniqueRule"],
 'D06.Open.Obj':"Dhrishtadyumna: go to Bhima's car at the crossing",'D06.Open.Fallback':'The car with the standing horses, south of you, and one man beside its wheel',
 'D06.Turn.Obj':'Follow what Bhima broke. Keep Visoka beside you','D06.Turn.Fallback':'Each trace lies further into their lines. If Visoka falls behind, he stops',
 'D06.Turn.Obj.Back':'Visoka has stopped. Go back to him','D06.Turn.Obj.Bhima':'Bhima is close. Go to him',
 'D06.Turn.Choice.Driver':"Write Visoka's account.",'D06.Turn.Choice.Driver.Note':'The order was to wait, and he waited.',
 'D06.Turn.Choice.Bhima':"Write Bhima's account.",'D06.Turn.Choice.Bhima.Note':'The car was called for, and did not come.',
 'D06.Close.Obj':'Give Ila the line for the roll',
 'Person.Dhrishtadyumna':'Dhrishtadyumna, commander of the Pandava host','Person.Visoka':"Visoka, Bhima's driver",
}

LEDGER = [
    ("INV.D06.Traces", "invention", "The three traces, Visoka's fear and the rule of walking beside him, the two accounts of Bhima's order and the line written on the roll are original to this game.", "Original", True),
]
PEOPLE = []
