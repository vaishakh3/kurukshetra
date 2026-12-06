"""Night of Day 14 authoring source: The Night That Continued. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). The battle going on by torchlight after Jayadratha's death, Krishna
sending Ghatotkacha against Karna because night is the rakshasas' hour, Ghatotkacha's illusions breaking the Kaurava host,
the Kauravas crying to Karna to use the dart he had from Indra and was keeping for Arjuna, the throw, Ghatotkacha making
himself vast as he fell so as to crush the men under him, and Krishna's gladness that the dart is spent are from the
Drona Parva and are only paraphrased. Vasu's drum and Mitra's lamp return from Day 4 (INV.D04.Son). Ghatotkacha answering
the drum's count, the count going on with no answer, and what Mitra does before dawn are inventions (INV.D14N.Answer).
"""
CHAPTER = {
    "id": "D14N", "order": 145, "day": 14, "titleKey": "D14N.Title", "timeBlock": "night-to-dawn", "perspective": "ghatotkacha", "closingPerspective": "bhima",
    "map": "Kurukshetra_Torchlit_Field", "lighting": "D14N_Torchlight_to_Dawn",
    "uniqueRule": "The Day 4 sound returns with one response missing.",
    "startBeat": "D14N.Open", "next": "D15", "entersWith": ["Fixed.D14.JayadrathaFalls"],
    "sourceLedger": ["DrP.D14N.Ghatotkacha", "INV.D14N.Answer"],
    "beats": [
 {"id":"D14N.Open","objective":"D14N.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D14N.Start","fallback":"D14N.Open.Fallback","completions":[
   {"id":"arrived","next":"D14N.Turn","writes":{}}]},
 {"id":"D14N.Turn","objective":"D14N.Turn.Obj","verbs":["walk","speak"],"saveAnchor":"D14N.Turn","fallback":"D14N.Turn.Fallback","perspective":"mitra","completions":[
   {"id":"carried_word_to_bhima","next":"D14N.Close","writes":{"set":{"D14N.Dawn":"carried_word_to_bhima"}}},
   {"id":"stayed_by_him","next":"D14N.Close","writes":{"set":{"D14N.Dawn":"stayed_by_him"}}}]},
 {"id":"D14N.Close","objective":"D14N.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D14N.End","fallback":"D14N.Close.Fallback","perspective":"bhima","fixedFacts":["Fixed.D14N.GhatotkachaFalls","Fixed.D14N.KarnaSpendsTheDart"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Drona Parva, night of the fourteenth day')
add('D14N.Open',[
 ('D14N.Open.Ghat.01','ghatotkacha',"You thought of me."),
 ('D14N.Open.Bhima.01','bhima',"I did. I wish I had not needed to. They did not stop at sunset. Men are killing by torchlight and cannot see whose face it is."),
 ('D14N.Open.Krishna.01','krishna',"Karna is breaking the line in the dark and nobody we have can stand in front of him tonight. Night is your people's hour, son of Bhima. Go against Karna.", *P),
 ('D14N.Open.Bhima.02','bhima',"Krishna. He is—"),
 ('D14N.Open.Ghat.02','ghatotkacha',"He is the one you thought of. Vasu! Do you still keep it?"),
 ('D14N.Open.Vasu.01','vasu',"Three and one, lord. Nothing else. Ten days now."),
 ('D14N.Open.Ghat.03','ghatotkacha',"Keep it tonight. After the one, I will answer. Then my father need not look for me. He can listen."),
 ('D14N.Open.Bhima.03','bhima',"Answer every time."),
 ('D14N.Open.Ghat.04','ghatotkacha',"Every time."),
 ('D14N.Open.Bhima.04','bhima',"There. That is him."),
 ('D14N.Open.Bhima.05','bhima',"Again. Further off. Good."),
 ('D14N.Open.Kaurava.01','soldier',"Karna! The sky is throwing stones. The dart! Use the dart, or none of us sees morning!", *P),
 ('D14N.Open.Karna.01','karna',"I have one throw of it. I have kept it for one man since the day I was given it.", *P),
 ('D14N.Open.Kaurava.02','soldier',"Then keep it for him. There will be no army left for him to fight."),
 ('D14N.Open.Karna.02','karna',"No. There will not. Arjuna, then, will have to be done some other way.", *P),
 ('D14N.Open.Ghat.05','ghatotkacha',"So that is what you were keeping. Then it was worth coming."),
 ('D14N.Open.Ghat.06','ghatotkacha',"Father. I will fall on them.", *P),
])
add('D14N.Turn',[
 ('D14N.Turn.Vasu.01','vasu',"Three. And one."),
 ('D14N.Turn.Vasu.02','vasu',"Mitra. He did not answer that one."),
 ('D14N.Turn.Mitra.01','mitra',"I heard. Keep beating. I will take the lamp out."),
 ('D14N.Turn.Mitra.02','mitra',"On the fourth day I held this up so one man could find his way back. He is longer than the light, lying down."),
 ('D14N.Turn.Vasu.03','vasu',"Three and one! Mitra, is he there? Three and one!"),
 ('D14N.Turn.Mitra.Carry','mitra',"His father is listening for an answer that is not coming. Somebody should say it to him in words. I will leave the lamp."),
 ('D14N.Turn.Mitra.Stay','mitra',"His father will know by the drum. He does not need me for that. Nobody should lie out here in the dark with no light by him."),
])
add('D14N.Close',[
 ('D14N.Close.Krishna.01','krishna',"Arjuna. That dart was yours. He had kept it for you since before any of this began, and now it is gone into the ground. I am glad. I will not pretend otherwise.", *P),
 ('D14N.Close.Arjuna.01','arjuna',"Do not say you are glad where Bhima can hear."),
 ('D14N.Close.Krishna.02','krishna',"He has heard. I would rather he heard it from me now than worked it out later."),
 ('D14N.Close.Bhima.Carry','bhima',"Mitra came and said it to my face. I made him say it twice. Then I walked here. I did not run. There was nothing to run to."),
 ('D14N.Close.Mitra.Carry','mitra',"I left the lamp by his head, lord. It has burned down."),
 ('D14N.Close.Bhima.Stay','bhima',"Nobody told me. The drum told me. Three and one, and then nothing, all night. I walked toward the one light that had not moved."),
 ('D14N.Close.Mitra.Stay','mitra',"I kept it lit, lord. I did not know what else there was to do for him."),
 ('D14N.Close.Bhima.01','bhima',"He was this long once. I said so to him ten days ago and he would not have it."),
 ('D14N.Close.Bhima.02','bhima',"Vasu. Beat it."),
 ('D14N.Close.Vasu.01','vasu',"Lord, he—"),
 ('D14N.Close.Bhima.03','bhima',"Beat it."),
 ('D14N.Close.Bhima.04','bhima',"When you think of me, I will come. I am thinking of you."),
 ('D14N.Close.Krishna.03','krishna',"Bhima. It is light. Drona is already in his car."),
 ('D14N.Close.Bhima.05','bhima',"Then keep the count, Vasu. Three and one. Leave the place after it empty."),
])

STRINGS = {
 'D14N.Title': 'The Night That Continued', 'D14N.Rule': CHAPTER["uniqueRule"],
 'D14N.Open.Obj':'Go against Karna','D14N.Open.Fallback':'Walk toward the torches. After the drum beats three and one, answer',
 'D14N.Answer':'Answer','D14N.Count':'Three and one',
 'D14N.Turn.Obj':'Take the lamp out to him','D14N.Turn.Fallback':'The drum is still beating three and one. Walk out past the torches',
 'D14N.Turn.Choice.Carry':'Carry word to Bhima','D14N.Turn.Choice.Carry.Sub':'Leave the lamp by his head and go',
 'D14N.Turn.Choice.Stay':'Stay by him','D14N.Turn.Choice.Stay.Sub':'Keep the lamp lit until it is light',
 'D14N.Close.Obj':'Go to your son','D14N.Close.Fallback':'Walk to the lamp',
 'D14N.Close.Kneel':'Kneel',
}

LEDGER = [
    ("INV.D14N.Answer", "invention", "Ghatotkacha answering Vasu's count so that his father can hear where he is, the count continuing with no answer after he falls, Mitra's choice before dawn (carrying word to Bhima or staying by the body with the lamp), and the lines given to Karna and the Kaurava soldier are original to this game. Vasu and Mitra are invented people from Day 4. The source gives the night battle by torchlight, Krishna sending Ghatotkacha against Karna, the illusions, the Kauravas urging Karna to use the dart kept for Arjuna, the throw, Ghatotkacha enlarging himself as he fell, and Krishna's gladness.", "Original", True),
]
PEOPLE = []
