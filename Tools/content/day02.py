"""Day 2 authoring source: The Standard in the Dust. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Hari, Kanu and the mended standard are inventions (INV.D02.Hari);
the Krauncha array and Bhima among the Kalingas are from the Bhishma Parva and are only paraphrased.
"""
CHAPTER = {
    "id": "D02", "order": 20, "day": 2, "titleKey": "D02.Title", "timeBlock": "dawn-to-dusk", "perspective": "arjuna",
    "map": "Kurukshetra_PandavaCamp+Field_West (Kalinga ground)", "lighting": "D02_WindDust_to_Dusk",
    "uniqueRule": "Banners lie. Find people by cloth repairs, hands and a recurring call.",
    "startBeat": "D02.Open", "next": "D03", "entersWith": ["Fixed.D01.UttaraFalls"],
    "sourceLedger": ["BhP.D02.Krauncha", "BhP.D02.Kalingas", "INV.D02.Hari"],
    "beats": [
 {"id":"D02.Open","objective":"D02.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D02.Start","fallback":"D02.Open.Fallback","completions":[
   {"id":"heard_mend","next":"D02.Wind","writes":{"facts":["D02.Spoke.Ila","D02.Know.Mend"]}},
   {"id":"walked_past","optional":True,"next":"D02.Wind","writes":{}}]},
 {"id":"D02.Wind","objective":"D02.Wind.Obj","verbs":["look","recognise","call.alongside"],"saveAnchor":"D02.Wind","fallback":"D02.Wind.Fallback","completions":[
   {"id":"read_mend","next":"D02.Kalinga","writes":{"facts":["D02.Found.Company"],"set":{"D02.Reading":"clean"},"recognise":{"arjuna":["hari"]}}},
   {"id":"misled_once","next":"D02.Kalinga","writes":{"facts":["D02.Found.Company"],"set":{"D02.Reading":"misled"},"recognise":{"arjuna":["hari"]}}}]},
 {"id":"D02.Kalinga","objective":"D02.Kalinga.Obj","verbs":["brace","evade"],"saveAnchor":"D02.Kalinga","skip":"held_struggling","skipSummary":"D02.Kalinga.Skip","fixedFacts":["Fixed.D02.KalingaKingFalls"],"completions":[
   {"id":"held_clean","next":"D02.Turn","writes":{"facts":["D02.Press.Clean"]}},
   {"id":"held_struggling","next":"D02.Turn","writes":{}}]},
 {"id":"D02.Turn","objective":"D02.Turn.Obj","verbs":["dismount","carry","speak"],"saveAnchor":"D02.Turn","fallback":"D02.Turn.Fallback","completions":[
   {"id":"carried_home","next":"D02.Close","writes":{"set":{"D02.Banner":"carried_home"},"roll":[{"id":"hari","status":"fallen","testimony":"Roll.Hari.StandardCarried"}]}},
   {"id":"left_with_company","next":"D02.Close","writes":{"set":{"D02.Banner":"left_with_company"},"roll":[{"id":"hari","status":"fallen","testimony":"Roll.Hari.StandardKept"}]}}]},
 {"id":"D02.Close","objective":"D02.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D02.End","completions":[
   {"id":"named_him","next":"@end","writes":{"facts":["D02.Roll.Answered"],"set":{"D02.RollAnswer":"named"}}},
   {"id":"gave_the_cloth","requires":{"value":"D02.Banner","is":"carried_home"},"next":"@end","writes":{"facts":["D02.Roll.Answered"],"set":{"D02.RollAnswer":"cloth"}}},
   {"id":"silent","next":"@end","writes":{"set":{"D02.RollAnswer":"silent"}}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D02.Open',[
 ('D02.Open.Ila.Trusts','ila',"You came back with an answer yesterday. I wrote it the way you said it."),
 ('D02.Open.Ila.Waits','ila',"The page for Vasu still has a gap in it. I left room."),
 ('D02.Open.Ila.Guarded','ila',"I wrote what I was given yesterday. It was not much."),
 ('D02.Open.Ila.Surprised','ila',"You saw him without being asked to look. I have not decided what to do with that."),
 ('D02.Open.Ila.00','ila',"The Matsya rope line is empty. Uttara's people and Shveta's struck their tents in the night and went to sit with Virata. Nobody has walked across that strip since."),
 ('D02.Open.Ila.01','ila',"The wind is from the east. By noon nobody will read a banner past forty paces."),
 ('D02.Open.Arjuna.01','arjuna',"Then how do the companies find each other?"),
 ('D02.Open.Ila.02','ila',"They don't. They find whoever is holding the pole."),
 ('D02.Open.Ila.03','ila',"Hari carries the horse standard for the left. He tore it on a cart hook two nights ago and I mended it. Dark red thread, low on the fly, shaped like a crooked leaf."),
 ('D02.Open.Ila.04','ila',"Three companies fly a horse on yellow. Only one of them has my bad sewing on it."),
 ('D02.Open.Arjuna.02','arjuna',"A crooked leaf, low on the fly."),
 ('D02.Open.Ila.05','ila',"And Hari calls two short, one long on the horn. He cannot keep time, so it is never quite the same twice. You will know it."),
 ('D02.Open.Krishna.01','krishna',"The array is the heron today. We are the beak. Come up."),
])
add('D02.Wind',[
 ('D02.Wind.Krishna.01','krishna',"Dhrishtadyumna has drawn us up as a heron in flight. The wind has other ideas about the wings.",'paraphrase','Bhishma Parva, second day: the Krauncha array'),
 ('D02.Wind.Krishna.02','krishna',"Three horses on yellow, and the dust between. Which is ours?"),
 ('D02.Wind.Arjuna.Whole','arjuna',"That cloth is whole. No mend."),
 ('D02.Wind.Krishna.Whole','krishna',"Then it is somebody's, and not ours. Look lower on the fly."),
 ('D02.Wind.Arjuna.Mend','arjuna',"There. Red thread, a crooked leaf. That is Ila's hand."),
 ('D02.Wind.Arjuna.NoMend','arjuna',"That one. Two short, one long, and the long one late."),
 ('D02.Wind.Krishna.Ack','krishna',"Then that is where the left is. Hold the rail."),
 ('D02.Wind.Arjuna.Wrong','arjuna',"That one. Bring us alongside."),
 ('D02.Wind.Krishna.Wrong','krishna',"We are alongside. Look at the men under it."),
 ('D02.Wind.Arjuna.Wrong2','arjuna',"Matsya spearmen. I read the cloth and not the hands."),
 ('D02.Wind.Krishna.Wrong2','krishna',"The cloth was honest. It simply was not speaking to you. Again."),
])
add('D02.Kalinga',[
 ('D02.Kalinga.Krishna.01','krishna',"The Kalingas are coming through on the left with their elephants. Bhima has gone down among them on foot.",'paraphrase','Bhishma Parva, second day: Bhima and the Kalingas'),
 ('D02.Kalinga.Arjuna.01','arjuna',"On foot?"),
 ('D02.Kalinga.Krishna.02','krishna',"He left the car when it was too slow for him. Watch the ground, not him. The wheels will tell you before your eyes do."),
 ('D02.Kalinga.Krishna.Clean','krishna',"You stood as if the car were a floor. Good."),
 ('D02.Kalinga.Krishna.Rough','krishna',"You are still standing. Today that is the whole of the lesson."),
 ('D02.Kalinga.Arjuna.02','arjuna',"The horns have stopped on that side."),
 ('D02.Kalinga.Krishna.03','krishna',"The king of the Kalingas is down, and his son with him. Bhima is walking back. He has not looked behind him once.",'paraphrase','Bhishma Parva, second day: Bhima and the Kalingas'),
 ('D02.Kalinga.Skip','', "The Kalinga press comes through the left. Arjuna keeps his feet on the car. Across the field Bhima, fighting on foot, kills the Kalinga king."),
])
add('D02.Turn',[
 ('D02.Turn.Arjuna.01','arjuna',"The horse standard is down."),
 ('D02.Turn.Krishna.01','krishna',"And nobody has picked it up. That tells you who was holding it."),
 ('D02.Turn.Kanu.01','kanu',"He blew the long one and then he sat down. I thought he was resting."),
 ('D02.Turn.Kanu.02','kanu',"I can carry it. I know the call. I am nearly as tall as the pole."),
 ('D02.Turn.Krishna.Choice','krishna',"A standard in camp tonight tells his people he is counted. A standard here tells forty men where to stand until dark. It will not do both."),
 ('D02.Turn.Arjuna.Home','arjuna',"It goes back to the woman who mended it. Fall in on Bhima's horse standard until dusk."),
 ('D02.Turn.Kanu.Home','kanu',"They won't see it. They will think the left is gone."),
 ('D02.Turn.Arjuna.Stay','arjuna',"Take it. Both hands, butt on your hip. Two short, one long."),
 ('D02.Turn.Kanu.Stay','kanu',"I will be late on the long one. So they know it is ours."),
 ('D02.Turn.Krishna.After','krishna',"Come up. The day is not finished because one thing in it is."),
])
add('D02.Close',[
 ('D02.Close.Ila.01','ila',"The left came in without its horn. I have been counting the gaps."),
 ('D02.Close.Ila.Cloth','ila',"That is my thread. You brought it back."),
 ('D02.Close.Ila.NoCloth','ila',"The horse standard is still out there. Somebody small is holding it. I could see it from the rope line, and it kept dipping."),
 ('D02.Close.Arjuna.Named','arjuna',"Hari. He blew the long call and sat down under his standard. He did not get up."),
 ('D02.Close.Ila.Named','ila',"Then he goes in the roll by his name and not by his banner. Thank you."),
 ('D02.Close.Ila.GaveCloth','ila',"You are not going to say it. All right. The cloth says it. I will write him down from the cloth."),
 ('D02.Close.Ila.Silent','ila',"Nothing? Then I write 'not seen' and wait for someone who will tell me."),
 ('D02.Close.Ila.02','ila',"Bhima came in whistling. They say he killed a king. He asked if there was food."),
])

STRINGS = {
 'D02.Title': 'The Standard in the Dust', 'D02.Rule': CHAPTER["uniqueRule"],

 'D02.Open.Obj':'Find Ila at the rope line before you ride','D02.Open.Fallback':'She is where she was yesterday, by the rope with the bells',
 'D02.Open.Speak':'Speak to Ila', 'D02.Open.Board':'Step up behind the wheel',
 'D02.Wind.Inspect':'Which standard will you inspect?',
 'D02.Wind.Obj':'Find the left company in the dust','D02.Wind.Fallback':'Three horse standards look alike. Hold your gaze on each one and look for the mend, low on the fly',
 'D02.Wind.East':'The eastern standard', 'D02.Wind.West':'The western standard',
 'D02.Wind.Middle':'The middle standard', 'D02.Wind.Another':'Look at another standard',
 'D02.Kalinga.Obj':'Keep your feet while the Kalingas come through','D02.Turn.Obj':'Go to the fallen standard','D02.Turn.Fallback':'It lies past the broken cart, where the company has stopped',
 'D02.Close.Obj':'Return to the rope line',
 'D02.Turn.Choice.Home':'Carry the standard back to camp yourself.','D02.Turn.Choice.Home.Note':'Ila will have the cloth. The company will have nothing to stand under.',
 'D02.Turn.Choice.Stay':'Put the standard in the boy\'s hands and leave it here.','D02.Turn.Choice.Stay.Note':'The company holds until dark. Nothing of Hari comes home.',
 'D02.Close.Choice.Named':'Tell her his name and how he fell.','D02.Close.Choice.Cloth':'Hand her the standard and say nothing.','D02.Close.Choice.Silent':'Say nothing.',
 'Roll.Hari.StandardCarried':'Fell under his standard. The cloth was carried in by Arjuna','Roll.Hari.StandardKept':'Fell under his standard. Kanu holds it on the left',
 'Person.Hari.ByMend':'The one with the mended horse','Person.Hari.Name':'Hari, standard-bearer of the left','Person.Kanu.Runner':'The company\'s runner',
 'Person.Matsya.Company':'A Matsya company','Person.Panchala.Company':'A Panchala company',
}
STRINGS.update({k: v for k, v in [(r[0], r[3]) for r in LINES if r[0].endswith('.Skip')]})
LINES = [r for r in LINES if not r[0].endswith('.Skip')]

LEDGER = [
    ("BhP.D02.Krauncha", "fixed", "On the second day the Pandava host is drawn up in the Krauncha (heron) array.", "Bhishma Parva (Ganguli), second day's battle", False),
    ("INV.D02.Hari", "invention", "Hari the standard-bearer, the boy Kanu, the mended horse standard and the look-alike banners are original to this game.", "Original", True),
]
PEOPLE = [
    {"id": "hari", "labels": {"arjuna": [{"key": "Person.Hari.ByMend", "kind": "association", "requires": "D02.Know.Mend"}, {"key": "Person.Hari.Name", "requires": "D02.Found.Company"}]}},
    {"id": "kanu", "labels": {"arjuna": [{"key": "Person.Kanu.Runner", "kind": "association"}]}},
]
