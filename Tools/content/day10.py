"""Day 10 authoring source: The Sky Above Bhishma. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Shikhandi set in front of Arjuna, Bhishma refusing to fight one who
was born a woman, Bhishma saying that the arrows which cut him are Arjuna's and not Shikhandi's, his fall from the car with
his head to the east so that he lies on the arrows and does not touch the ground, his choosing to live until the sun turns
north, the kings' cushions refused, and Arjuna's three arrows set as a pillow are from the Bhishma Parva and are only
paraphrased. Shikhandi walking out on foot, the glove gesture returning, the arrows loosed one at a time as play, and the
question of whether Arjuna sits or stands apart are inventions (INV.D10.Sky).
"""
CHAPTER = {
    "id": "D10", "order": 100, "day": 10, "titleKey": "D10.Title", "timeBlock": "morning-to-dusk", "perspective": "shikhandi",
    "turnPerspective": "arjuna", "closingPerspective": "arjuna",
    "map": "Kurukshetra_Field_Centre", "lighting": "D10_Morning_to_Dusk",
    "uniqueRule": "Two perspectives, switched only at legible moments; the Day 1 gesture returns.",
    "startBeat": "D10.Open", "next": "D11", "entersWith": ["Know.Gesture.Bhishma", "Fixed.D09.BhishmaTellsTheWay"],
    "sourceLedger": ["BhP.D10.Fall", "INV.D10.Sky"],
    "beats": [
 {"id":"D10.Open","objective":"D10.Open.Obj","verbs":["walk","shoot","speak"],"saveAnchor":"D10.Start","fallback":"D10.Open.Fallback","completions":[
   {"id":"stood_in_front","next":"D10.Turn","writes":{}}]},
 {"id":"D10.Turn","objective":"D10.Turn.Obj","verbs":["shoot","speak"],"saveAnchor":"D10.Turn","fallback":"D10.Turn.Fallback","fixedFacts":["Fixed.D10.BhishmaFalls"],"completions":[
   {"id":"fell","next":"D10.Close","writes":{}}]},
 {"id":"D10.Close","objective":"D10.Close.Obj","verbs":["walk","shoot","speak"],"saveAnchor":"D10.End","fixedFacts":["Fixed.D10.BhishmaLives"],"completions":[
   {"id":"sat_with_him","next":"@end","writes":{"set":{"D10.Visit":"sat_with_him"}}},
   {"id":"stood_apart","next":"@end","writes":{"set":{"D10.Visit":"stood_apart"}}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D10.Open',[
 ('D10.Open.Krishna.01','krishna',"You know where you stand, Shikhandi. Between his car and this one, where he cannot help seeing you."),
 ('D10.Open.Shikhandi.01','shikhandi',"I have stood in front of him for nine days. He looks at the man on my left, and then at the man on my right."),
 ('D10.Open.Arjuna.01','arjuna',"Today he has nowhere else to look."),
 ('D10.Open.Shikhandi.02','shikhandi',"I was told all my life that I was born for this. Nobody said I would be the door, and another man would walk through it."),
 ('D10.Open.Krishna.02','krishna',"Then be a door that he has to look at."),
 ('D10.Open.Shikhandi.03','shikhandi',"Bhishma! Son of Ganga! I am in front of you. Lift that bow."),
 ('D10.Open.Bhishma.01','bhishma',"Shoot, or do not shoot. I will not fight you. To me you are as the Maker made you: Drupada's daughter.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Open.Shikhandi.04','shikhandi',"He has put it down. He has put the bow across his knees."),
 ('D10.Open.Shikhandi.05','shikhandi',"Look at me. I have hit you three times. Look at me!"),
 ('D10.Open.Bhishma.02','bhishma',"I felt them. They are honest arrows. I am waiting for the others."),
 ('D10.Open.Shikhandi.06','shikhandi',"He is looking past my shoulder. He is looking at the car behind me."),
])
add('D10.Turn',[
 ('D10.Turn.Krishna.01','krishna',"Now. Over his shoulder. He has set his bow down for one of you and he will not pick it up for the other."),
 ('D10.Turn.Arjuna.Gesture','arjuna',"His thumb is on the crease of his glove. He did that when I was small, while he waited for me to finish what I was saying."),
 ('D10.Turn.Arjuna.NoGesture','arjuna',"His thumb is on the crease of his glove. I have seen him do that. He is waiting."),
 ('D10.Turn.Krishna.Wait','krishna',"He is waiting, Arjuna. Do not make him wait in front of both armies."),
 ('D10.Turn.Bhishma.01','bhishma',"That one was not Shikhandi's."),
 ('D10.Turn.Bhishma.02','bhishma',"These come in one line, like a word said clearly. They are Arjuna's arrows, not Shikhandi's.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Turn.Shikhandi.01','shikhandi',"They pass my ear. I can feel each one go by."),
 ('D10.Turn.Bhishma.03','bhishma',"There is not a finger's width left on me without one. Good. That is how it should be done.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Turn.Arjuna.01','arjuna',"Grandfather."),
 ('D10.Turn.Krishna.02','krishna',"He is going over. Head to the east. Watch: he does not touch the ground.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Turn.Shikhandi.02','shikhandi',"It has stopped. Listen. Both sides have stopped."),
])
add('D10.Close',[
 ('D10.Close.Bhishma.01','bhishma',"Do not carry me. The sun is still in the south. I will lie here until it turns north, and then I will go.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Close.Bhishma.02','bhishma',"My head hangs down. Give me a pillow.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Close.Yudhishthira.01','yudhishthira',"They are bringing him silk. Look at them, both sides, running with cushions."),
 ('D10.Close.Bhishma.03','bhishma',"Not those. Those are for a bed in a house. Arjuna. You know what this bed wants.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Close.Arjuna.01','arjuna',"Three. Under the head. I know."),
 ('D10.Close.Bhishma.04','bhishma',"There. That is a pillow that goes with the bed. Now I can see the sky.", 'paraphrase', 'Bhishma Parva, tenth day'),
 ('D10.Close.Shikhandi.01','shikhandi',"Nobody has said my name since he fell."),
 ('D10.Close.Krishna.01','krishna',"He said it this morning, to your face. It is more than he gave you in nine days."),
 ('D10.Close.Bhishma.05','bhishma',"Arjuna. The kings will stand round me till dark because they do not know what else to do. You need not."),
 ('D10.Close.Arjuna.Sat','arjuna',"I am sitting down, grandfather. You used to wait for me to finish."),
 ('D10.Close.Bhishma.Sat','bhishma',"Then finish. I have until the sun turns."),
 ('D10.Close.Arjuna.Stood','arjuna',"I will stand over here, where you cannot see me."),
 ('D10.Close.Bhishma.Stood','bhishma',"I can see the sky. It is enough. Stand where you can bear to."),
 ('D10.Close.Krishna.02','krishna',"He fell, and he is alive, and tomorrow there is still a war. Drona will lead them."),
])

STRINGS = {
 'D10.Title': "The Sky Above Bhishma", 'D10.Rule': CHAPTER["uniqueRule"],
 'D10.Open.Obj':"Stand where Bhishma has to see you",'D10.Open.Fallback':'You are Shikhandi. Walk out in front of the palm standard',
 'D10.Open.Obj.Shoot':'Shoot him','D10.Open.Fallback.Shoot':'He will not lift his bow. Loose three arrows',
 'D10.Turn.Obj':"Over Shikhandi's shoulder",'D10.Turn.Fallback':'You are Arjuna again. Each arrow is yours to loose; nothing happens until you do',
 'D10.Close.Obj':'Go to him','D10.Close.Fallback':'He lies on the arrows, between the two armies',
 'D10.Close.Obj.Pillow':'Give him a pillow','D10.Close.Fallback.Pillow':'Set three arrows in the ground under his head',
 'D10.Close.Obj.Choose':'The kings are standing',
 'D10.Close.Choice.Sit':'Sit down beside him','D10.Close.Choice.Sit.Sub':'On the ground, where he can see you',
 'D10.Close.Choice.Stand':'Stand apart','D10.Close.Choice.Stand.Sub':'Behind his head, out of his sight',
}

LEDGER = [
    ("INV.D10.Sky", "invention", "Shikhandi walking out on foot and speaking of being a door, the glove gesture returning from Day 1, the arrows loosed one at a time as play, the field falling silent as staging, and the question of whether Arjuna sits beside Bhishma or stands apart are original to this game. In the source Shikhandi and Arjuna are both on cars.", "Original", True),
]
PEOPLE = []
