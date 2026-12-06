"""Day 8 authoring source: A Son of Two Worlds. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Iravan, Arjuna's son by the Naga princess Ulupi, coming to the war with
his horsemen, his cavalry fight with the sons of Subala, and his death at the hands of the rakshasa Alambusha, who fights by
illusion, are from the Bhishma Parva and are only paraphrased. Regional traditions about Iravan differ and are not merged here.
The reed margin, the old Naga woman Manika, the rider Tura, the unsent word from Ulupi and the reed left standing in the
ground are inventions (INV.D08.Margin).
"""
CHAPTER = {
    "id": "D08", "order": 80, "day": 8, "titleKey": "D08.Title", "timeBlock": "dawn-to-dusk", "perspective": "iravan", "closingPerspective": "naga_witness",
    "map": "Kurukshetra_ReedMargin+Field_East", "lighting": "D08_Dawn_to_Dusk",
    "uniqueRule": "A boundary between the familiar and the uncanny moves under the player.",
    "startBeat": "D08.Open", "next": "D09", "entersWith": [],
    "sourceLedger": ["BhP.D08.Iravan", "INV.D08.Margin"],
    "beats": [
 {"id":"D08.Open","objective":"D08.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D08.Start","fallback":"D08.Open.Fallback","completions":[
   {"id":"arrived","next":"D08.Turn","writes":{}}]},
 {"id":"D08.Turn","objective":"D08.Turn.Obj","verbs":["walk","speak","brace","evade"],"saveAnchor":"D08.Turn","fallback":"D08.Turn.Fallback","completions":[
   {"id":"message_passed","next":"D08.Close","writes":{"set":{"D08.Message":"message_passed"}}},
   {"id":"sign_left","next":"D08.Close","writes":{"set":{"D08.Message":"sign_left"}}}]},
 {"id":"D08.Close","objective":"D08.Close.Obj","verbs":["walk","read","speak"],"saveAnchor":"D08.End","perspective":"naga_witness","fixedFacts":["Fixed.D08.IravanFalls"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D08.Open',[
 ('D08.Open.Manika.01','manika',"You slept in the reeds again. There is a tent with your father's mark on it, and a bed in it nobody has lain in."),
 ('D08.Open.Iravan.01','iravan',"The ground is honest here, Manika. It is wet where it looks wet."),
 ('D08.Open.Manika.02','manika',"Eight days. You have ridden for him eight days and stood in front of him once."),
 ('D08.Open.Iravan.02','iravan',"He knew my name. He asked after the horses.", 'paraphrase', 'Bhishma Parva'),
 ('D08.Open.Manika.03','manika',"Your mother did not send you with horses only. She sent a word for him. I heard her give it to you at the water."),
 ('D08.Open.Iravan.03','iravan',"She does not ask him to come back. She asks him to know my face. How does a man say that to his father across a camp?"),
 ('D08.Open.Manika.04','manika',"Aloud. Today. Or to someone who will."),
 ('D08.Open.Tura.01','tura',"Lord. Subala's sons are out on the flank with their hill horse. They are asking for the river prince by name.", 'paraphrase', 'Bhishma Parva, eighth day'),
 ('D08.Open.Iravan.04','iravan',"Then the word waits until evening. Bring my horse to the edge of the reeds, Tura."),
 ('D08.Open.Manika.05','manika',"Evening. Your mother's people say that at the margin, and the margin moves."),
])
add('D08.Turn',[
 ('D08.Turn.Tura.01','tura',"Six of Subala's sons came, lord, and their horses are going home without them. The flank is yours.", 'paraphrase', 'Bhishma Parva, eighth day'),
 ('D08.Turn.Iravan.01','iravan',"Then why has the light gone red?"),
 ('D08.Turn.Tura.02','tura',"Lord?"),
 ('D08.Turn.Iravan.02','iravan',"There were no reeds on this ground this morning. Stand still, Tura. Tell me what you see."),
 ('D08.Turn.Tura.03','tura',"Dust. Our dead and theirs. You, looking at nothing."),
 ('D08.Turn.Alambusha.01','alambusha',"He sees the field, river prince. You see what I let you. Duryodhana sent me because steel had failed with you.", 'paraphrase', 'Bhishma Parva, eighth day'),
 ('D08.Turn.Iravan.03','iravan',"Alambusha. My mother's people make this kind of water too. I know where its edge is."),
 ('D08.Turn.Alambusha.02','alambusha',"Then walk to it. It will not be where you left it."),
 ('D08.Turn.Iravan.04','iravan',"Tura. Stay on the dry ground. Whatever I look like in a moment, stay there."),
 ('D08.Turn.Iravan.Pass','iravan',"Ride to Arjuna's car. Say: Ulupi does not ask you to come back. She asks you to know his face. Say it as I said it."),
 ('D08.Turn.Tura.Pass','tura',"She asks you to know his face. I have it, lord. I will not change a word."),
 ('D08.Turn.Iravan.Sign','iravan',"No. He would hear it from a stranger's mouth, in the middle of a fight. Let him find it."),
 ('D08.Turn.Iravan.Sign2','iravan',"A river reed, cut and set upright in dry ground. My mother's people mark a crossing so. He lived among them a year. He will know it or he will not."),
 ('D08.Turn.Alambusha.03','alambusha',"Finished with your errands? Come over the edge, boy."),
 ('D08.Turn.Iravan.05','iravan',"I am over it. I was born over it."),
 ('D08.Turn.Alambusha.04','alambusha',"So was I. That is why they sent me and not a man."),
 ('D08.Turn.Tura.04','tura',"Lord! Lord, he is behind you, he is not where you are looking!"),
])
add('D08.Close',[
 ('D08.Close.Manika.01','manika',"The reeds have gone back to where they grow. The field is only a field again."),
 ('D08.Close.Tura.01','tura',"I stayed on the dry ground, mother. He told me to. I saw him fight the air, and then I saw him fall.", 'paraphrase', 'Bhishma Parva, eighth day'),
 ('D08.Close.Manika.02','manika',"And his father?"),
 ('D08.Close.Tura.Pass','tura',"I said it at his wheel. Every word. He did not stop the car. He looked at me for as long as a man looks at a runner, and then they told him the rest."),
 ('D08.Close.Manika.Pass','manika',"Then he has the word and the news in one hour, and will not know which came first."),
 ('D08.Close.Tura.Sign','tura',"He does not know yet. The reed is standing where my lord set it. Nobody has come."),
 ('D08.Close.Manika.Sign','manika',"Somebody will ride past it. Whether he looks down is not ours to arrange."),
 ('D08.Close.Manika.03','manika',"Arjuna will weep tonight. They say he wept for him as for a son he had raised.", 'paraphrase', 'Bhishma Parva, eighth day'),
 ('D08.Close.Manika.04','manika',"I will tell her he slept in the reeds. She will like that he slept in the reeds."),
])

STRINGS = {
 'D08.Title': "A Son of Two Worlds", 'D08.Rule': CHAPTER["uniqueRule"],
 'D08.Open.Obj':'Walk out of the reeds','D08.Open.Fallback':'Manika is at the edge of the water, toward the camp',
 'D08.Turn.Obj':'Find the edge of the false ground','D08.Turn.Fallback':'Tura stands on the dry ground. The edge moves: go to where he is now',
 'D08.Turn.Obj.Word':'Tura can carry one thing. Choose it','D08.Turn.Obj.Fight':'Alambusha',
 'D08.Turn.Choice.Pass':"Give Tura your mother's word to carry to Arjuna",'D08.Turn.Choice.Pass.Sub':'He will hear it today, from a rider, in the fighting',
 'D08.Turn.Choice.Sign':'Set a cut reed upright in the dry ground','D08.Turn.Choice.Sign.Sub':'He may find it and know it. He may never pass this way',
 'D08.Close.Obj':'Manika: go to the place where he fell','D08.Close.Fallback':'Tura is waiting on the dry ground, east of the reeds',
 'Person.Iravan':'Iravan, son of Arjuna and Ulupi','Person.Manika':'Manika, of the river people','Person.Tura':"Tura, Iravan's rider",'Person.Alambusha':'Alambusha, the rakshasa',
}

LEDGER = [
    ("INV.D08.Margin", "invention", "The reed margin, Manika, the rider Tura, Ulupi's unsent word and the reed set upright in the ground are original to this game. The false ground stands for Alambusha's illusion, which the source describes only as maya.", "Original", True),
]
PEOPLE = []
