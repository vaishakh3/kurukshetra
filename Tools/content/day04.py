"""Day 4 authoring source: Another Sky. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Bhima's fight on foot against the elephant division and Ghatotkacha's
evening assault that drives the Kaurava host back are from the Bhishma Parva and are only paraphrased. The morning meal,
the drummer Vasu and the lamp-bearer Mitra as anchors, the shifting ground and the farewell are inventions (INV.D04.Son).
"""
CHAPTER = {
    "id": "D04", "order": 40, "day": 4, "titleKey": "D04.Title", "timeBlock": "dawn-to-dusk", "perspective": "bhima", "closingPerspective": "arjuna",
    "map": "Kurukshetra_PandavaCamp+Field_EasternRise", "lighting": "D04_Clear_to_OtherSky_to_Dusk",
    "uniqueRule": "Apparent scale and distance shift; fixed sound and sight anchors stay true.",
    "startBeat": "D04.Open", "next": "D05", "entersWith": ["Fixed.D03.ArjunaRestrainsKrishna"],
    "sourceLedger": ["BhP.D04.Bhima", "BhP.D04.Ghatotkacha", "INV.D04.Son"],
    "beats": [
 {"id":"D04.Open","objective":"D04.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D04.Start","fallback":"D04.Open.Fallback","completions":[
   {"id":"ate_with_him","next":"D04.Rise","writes":{"facts":["D04.Ate.WithSon"]}},
   {"id":"sent_him_on","optional":True,"next":"D04.Rise","writes":{}}]},
 {"id":"D04.Rise","objective":"D04.Rise.Obj","verbs":["walk","strike","brace","evade"],"saveAnchor":"D04.Rise","skip":"held_rough","skipSummary":"D04.Rise.Skip","completions":[
   {"id":"held_clean","next":"D04.Sky","writes":{"facts":["D04.Rise.Clean"]}},
   {"id":"held_rough","next":"D04.Sky","writes":{}}]},
 {"id":"D04.Sky","objective":"D04.Sky.Obj","verbs":["walk","listen","look"],"saveAnchor":"D04.Sky","fallback":"D04.Sky.Fallback",
  "fixedFacts":["Fixed.D04.GhatotkachaRoutsKauravas"],"completions":[
   {"id":"found_both","next":"D04.Farewell","writes":{"facts":["D04.Found.Vasu","D04.Found.Mitra"]}}]},
 {"id":"D04.Farewell","objective":"D04.Farewell.Obj","verbs":["walk","speak"],"saveAnchor":"D04.Farewell","completions":[
   {"id":"called_back","next":"D04.Close","writes":{"set":{"D04.Farewell":"called_back"},"facts":["D04.Son.Embraced"]}},
   {"id":"let_him_go_laughing","next":"D04.Close","writes":{"set":{"D04.Farewell":"let_him_go_laughing"}}}]},
 {"id":"D04.Close","objective":"D04.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D04.End","completions":[
   {"id":"heard_roll","next":"@end","writes":{"facts":["D04.Roll.Heard"]}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D04.Open',[
 ('D04.Open.Ghat.01','ghatotkacha',"Father. You are stirring that pot the way you swing the mace."),
 ('D04.Open.Bhima.01','bhima',"It is my pot. Sit down. You are blocking the fire from half the camp."),
 ('D04.Open.Ghat.02','ghatotkacha',"Mother sent forest honey. She said you would say you had no time, and that I was to stand here until you had."),
 ('D04.Open.Bhima.02','bhima',"She is right about most things. Give it here. Eat. You were this long when I first held you, and you ate more than I did then too."),
 ('D04.Open.Ghat.03','ghatotkacha',"I was never that long."),
 ('D04.Open.Bhima.03','bhima',"You were. And bald as the pot. They named you for it."),
 ('D04.Open.Ghat.04','ghatotkacha',"When you think of me, I will come. That was what I promised when I was that long. Think of me today."),
 ('D04.Open.Bhima.04','bhima',"I think of you every time I am hungry. Go on. The rise in the east is mine this morning."),
])
add('D04.Rise',[
 ('D04.Rise.Vasu.01','vasu',"Three and one, lord. I beat three and one and nothing else. If you lose the line, walk to the drum."),
 ('D04.Rise.Mitra.01','mitra',"And I keep the lamp on the pole. It does not move unless I am dead."),
 ('D04.Rise.Bhima.01','bhima',"Good. Stay where you are, both of you. I am going down to the elephants."),
 ('D04.Rise.Bhima.02','bhima',"They have sent the elephant division at the rise. Then the rise is where I stand.",'paraphrase','Bhishma Parva, fourth day: Bhima on foot against the elephants'),
 ('D04.Rise.Bhima.Clean','bhima',"That is one. Send the next."),
 ('D04.Rise.Bhima.Rough','bhima',"That is one. My ears are ringing. Send the next."),
 ('D04.Rise.Bhima.03','bhima',"There are too many. The sun is going, and my arm with it. Son. I am thinking of you."),
 ('D04.Rise.Skip','',"Bhima holds the eastern rise on foot against the elephants until the light begins to fail and his arm with it. He thinks of his son."),
])
add('D04.Sky',[
 ('D04.Sky.Ghat.01','ghatotkacha',"You thought of me."),
 ('D04.Sky.Bhima.01','bhima',"The ground has gone wrong. The rise was forty paces. Now it is four hundred."),
 ('D04.Sky.Ghat.02','ghatotkacha',"It is my sky now. It is unkind to their eyes. I am sorry that it is unkind to yours as well."),
 ('D04.Sky.Bhima.02','bhima',"Vasu's drum. Three and one. That at least is where it was."),
 ('D04.Sky.Vasu.01','vasu',"Lord! You were as tall as a tree and then you were not there at all. I kept the count."),
 ('D04.Sky.Bhima.03','bhima',"You kept it. Keep it still. Where is the lamp?"),
 ('D04.Sky.Mitra.01','mitra',"I thought the pole had grown. It was only the shadow. I have not moved, lord."),
 ('D04.Sky.Bhima.04','bhima',"Nor has anything, then. Only the look of it."),
 ('D04.Sky.Ghat.03','ghatotkacha',"They are running, Father. Their whole host, back upon itself, and the sun not yet down.",'paraphrase','Bhishma Parva, fourth day: Ghatotkacha drives the Kaurava host back at evening'),
])
add('D04.Farewell',[
 ('D04.Farewell.Bhima.01','bhima',"Forty paces. It is forty paces again."),
 ('D04.Farewell.Ghat.01','ghatotkacha',"It always was. I only borrowed the look of it."),
 ('D04.Farewell.Bhima.02','bhima',"You frightened my drummer."),
 ('D04.Farewell.Ghat.02','ghatotkacha',"I frightened your enemies more. Mother will ask whether you ate."),
 ('D04.Farewell.Ghat.03','ghatotkacha',"I go back to my own people tonight. Think of me, and I will come."),
 ('D04.Farewell.Bhima.Called','bhima',"Wait. Come here. You are too big to carry now, so stand still and be held."),
 ('D04.Farewell.Ghat.Called','ghatotkacha',"You are crushing the honey jar, Father."),
 ('D04.Farewell.Bhima.Laugh','bhima',"Go, then. And tell her I ate twice, and that her son blocks out the sun."),
 ('D04.Farewell.Ghat.Laugh','ghatotkacha',"She knows. She says I have it from you."),
])
add('D04.Close',[
 ('D04.Close.Ila.01','ila',"The east held. They are saying the sky itself changed sides."),
 ('D04.Close.Arjuna.01','arjuna',"My brother's son came when he was thought of."),
 ('D04.Close.Ila.02','ila',"Then I will write that. 'Came when thought of.' It is a good line to have beside a name."),
 ('D04.Close.Ila.03','ila',"Vasu kept his count the whole time. Three and one. I have written that too."),
])

STRINGS = {
 'D04.Title': 'Another Sky', 'D04.Rule': CHAPTER["uniqueRule"],
 'D04.Open.Obj':'Bhima: tend the pot at the cooking fire','D04.Open.Fallback':'The fire with the great pot, east of the rope line',
 'D04.Rise.Obj':'Hold the eastern rise','D04.Rise.Obj.Go':'Walk down to the elephants',
 'D04.Sky.Obj':'Find Vasu by his drum','D04.Sky.Fallback':'Three beats and one. The drum is louder when you face it',
 'D04.Sky.Obj.Lamp':'Find Mitra by his lamp','D04.Sky.Fallback.Lamp':'The lamp on the pole is the one light that does not swim',
 'D04.Farewell.Obj':'Walk the rise with your son','D04.Close.Obj':'Arjuna: return to the rope line',
 'D04.Farewell.Choice.Called':'Call him back and hold him.','D04.Farewell.Choice.Called.Note':'He will remember being held.',
 'D04.Farewell.Choice.Laugh':'Let him go, laughing.','D04.Farewell.Choice.Laugh.Note':'He will remember the laugh.',
 'Person.Ghatotkacha':'Ghatotkacha, son of Bhima and Hidimbi',
}
STRINGS.update({k: v for k, v in [(r[0], r[3]) for r in LINES if r[0].endswith('.Skip')]})
LINES = [r for r in LINES if not r[0].endswith('.Skip')]

LEDGER = [
    ("BhP.D04.Bhima", "fixed", "On the fourth day Bhima fights on foot with his mace against the elephant division.", "Bhishma Parva (Ganguli), fourth day's battle", False),
    ("INV.D04.Son", "invention", "The morning meal and honey, Vasu's drum and Mitra's lamp, the shifting ground and the farewell are original to this game.", "Original", True),
]
PEOPLE = []
