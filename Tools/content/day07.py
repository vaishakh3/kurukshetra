"""Day 7 authoring source: A Teacher's Habit. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Drona killing Shankha, son of Virata, on the seventh day, with Virata
on his son's car, and Virata's sons Uttara and Shveta having fallen on the first day, are from the Bhishma Parva and are only
paraphrased. The practice at the butts, Drona's count of two low and one high, its change on the field, the butt-keeper Girika
and the arrows left in the straw are inventions (INV.D07.Count).
"""
CHAPTER = {
    "id": "D07", "order": 70, "day": 7, "titleKey": "D07.Title", "timeBlock": "dawn-to-dusk", "perspective": "arjuna", "closingPerspective": "matsya_witness",
    "map": "Kurukshetra_PracticeGround+Field_East", "lighting": "D07_Dawn_to_Dusk",
    "uniqueRule": "A learned rhythm returns in an exchange, altered by one beat.",
    "startBeat": "D07.Open", "next": "D08", "entersWith": [],
    "sourceLedger": ["BhP.D07.Shankha", "INV.D07.Count"],
    "beats": [
 {"id":"D07.Open","objective":"D07.Open.Obj","verbs":["walk","speak","brace","evade"],"saveAnchor":"D07.Start","fallback":"D07.Open.Fallback","completions":[
   {"id":"arrived","next":"D07.Turn","writes":{}}]},
 {"id":"D07.Turn","objective":"D07.Turn.Obj","verbs":["ride","brace","evade"],"saveAnchor":"D07.Turn","fallback":"D07.Turn.Fallback","completions":[
   {"id":"recognised_change","next":"D07.Close","writes":{"set":{"D07.Rhythm":"recognised_change"}}},
   {"id":"answered_old_rhythm","next":"D07.Close","writes":{"set":{"D07.Rhythm":"answered_old_rhythm"}}}]},
 {"id":"D07.Close","objective":"D07.Close.Obj","verbs":["walk","read","speak"],"saveAnchor":"D07.End","perspective":"matsya_witness","fixedFacts":["Fixed.D07.ShankhaFalls"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D07.Open',[
 ('D07.Open.Shankha.01','shankha',"Arjuna. They have put me against Drona's wing today. You had him for twelve years. Give me one morning."),
 ('D07.Open.Arjuna.01','arjuna',"What do you want of him?"),
 ('D07.Open.Shankha.02','shankha',"How he looses. My father says every teacher keeps a count he does not know he keeps."),
 ('D07.Open.Arjuna.02','arjuna',"He does. Two low, a breath, one high. He taught it to us with blunt reeds until we stopped flinching."),
 ('D07.Open.Shankha.03','shankha',"Then stand there and be me. I will be him. Girika, the blunt ones."),
 ('D07.Open.Girika.01','girika',"Blunt, lord. I wrapped the heads myself."),
 ('D07.Open.Shankha.Count','shankha',"Two low. A breath. One high."),
 ('D07.Open.Shankha.04','shankha',"Two low, a breath, one high. I have it."),
 ('D07.Open.Arjuna.03','arjuna',"You have it from me. Have it from him before you trust it."),
 ('D07.Open.Shankha.05','shankha',"You sound like my father. He lost two sons on the first day. He tells me everything twice now.", 'paraphrase', 'Bhishma Parva, first day'),
 ('D07.Open.Girika.02','girika',"I will leave his arrows in the straw, lord. He likes to see at evening how the morning went."),
])
add('D07.Turn',[
 ('D07.Turn.Krishna.01','krishna',"Drona's standard: the water-pot on the altar. Virata's son is on your right hand, with the old king beside him.", 'paraphrase', 'Bhishma Parva, seventh day'),
 ('D07.Turn.Arjuna.01','arjuna',"Hold here. I know how he opens."),
 ('D07.Turn.Krishna.02','krishna',"You know how he opened when you were twelve."),
 ('D07.Turn.Arjuna.Seen','arjuna',"Low again. He has left the high one out."),
 ('D07.Turn.Krishna.Seen','krishna',"He has not left it out. Look to your right."),
 ('D07.Turn.Krishna.Old','krishna',"That one was low. You stepped aside for a man who taught you, and he is not on that car."),
 ('D07.Turn.Arjuna.Old','arjuna',"Then where is the high one?"),
 ('D07.Turn.Krishna.Old2','krishna',"Look to your right."),
 ('D07.Turn.Arjuna.02','arjuna',"Shankha!"),
 ('D07.Turn.Drona.01','drona',"He came on counting aloud, Arjuna, the way you used to. I gave him the number he was waiting for."),
 ('D07.Turn.Arjuna.03','arjuna',"You changed it."),
 ('D07.Turn.Drona.02','drona',"I heard it said back to me. A habit that can be said aloud is no longer mine to keep."),
 ('D07.Turn.Krishna.03','krishna',"Virata is still on that car. Take their eyes off him while he gets down.", 'paraphrase', 'Bhishma Parva, seventh day'),
])
add('D07.Close',[
 ('D07.Close.Girika.01','girika',"Two low and one high. He shot the count into the straw so that he would not forget it."),
 ('D07.Close.Arjuna.01','arjuna',"Girika. I gave him that count."),
 ('D07.Close.Girika.02','girika',"You gave him what you had, lord. Did it hold? For you?"),
 ('D07.Close.Arjuna.Seen','arjuna',"I saw it change. I stood right. And I was not the one he had changed it for."),
 ('D07.Close.Arjuna.Old','arjuna',"No. I answered the man who taught me, and he was not there."),
 ('D07.Close.Girika.03','girika',"Then the king has no son left on this field. I will take him these. He counts things too, now.", 'paraphrase', 'Bhishma Parva'),
 ('D07.Close.Arjuna.02','arjuna',"Leave one in the straw."),
 ('D07.Close.Girika.04','girika',"Which?"),
 ('D07.Close.Arjuna.03','arjuna',"The high one."),
])

STRINGS = {
 'D07.Title': "A Teacher's Habit", 'D07.Rule': CHAPTER["uniqueRule"],
 'D07.Open.Obj':'Go to the practice ground','D07.Open.Fallback':'The ring of posts and the straw butts, west of the camp lane',
 'D07.Open.Obj.Drill':"Learn Drona's count: two low, a breath, one high",
 'D07.Turn.Obj':"Ride to Drona's front",'D07.Turn.Fallback':'Krishna drives. Watch the water-pot standard',
 'D07.Turn.Obj.Stand':'Answer his count','D07.Turn.Obj.Cover':'Shankha has fallen',
 'D07.Close.Obj':"Girika: draw the morning's arrows from the butt",'D07.Close.Fallback':'The straw butt in the practice ring',
 'Person.Shankha':'Shankha, son of Virata','Person.Girika':'Girika, keeper of the Matsya butts',
}

LEDGER = [
    ("INV.D07.Count", "invention", "The morning practice, Drona's count of two low and one high and its change on the field, Girika the butt-keeper and the arrows left in the straw are original to this game.", "Original", True),
]
PEOPLE = []
