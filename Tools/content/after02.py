"""Aftermath 2 authoring source: The Question. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Sanjaya as the blind king's narrator, granted sight of the field,
and Dhritarashtra's opening question of what his sons and Pandu's sons did at Kurukshetra are the frame of the Bhishma
Parva and are only paraphrased. Dhritarashtra's failures to restrain Duryodhana at the dice hall and at Krishna's embassy
are from the Sabha and Udyoga Parvas. The scene in the emptied hall, the king's last question, the choice of whether
Sanjaya answers it or lets the silence stand, and everything said after it are inventions (INV.A02.Hall).
"""
CHAPTER = {
    "id": "A02", "order": 200, "day": 19, "titleKey": "A02.Title", "timeBlock": "night", "perspective": "sanjaya",
    "map": "The_Blind_Kings_Hall", "lighting": "A02_Lamp",
    "uniqueRule": "A real-time scene held long enough for control to matter.",
    "startBeat": "A02.Open", "next": "@credits", "entersWith": ["Fixed.A01.KarnaRevealed"],
    "sourceLedger": ["FRAME.Sanjaya", "INV.A02.Hall"],
    "beats": [
 {"id":"A02.Open","objective":"A02.Open.Obj","verbs":["walk","speak"],"saveAnchor":"A02.Start","fallback":"A02.Open.Fallback","completions":[
   {"id":"arrived","next":"A02.Turn","writes":{}}]},
 {"id":"A02.Turn","objective":"A02.Turn.Obj","verbs":["answer","wait"],"saveAnchor":"A02.Turn","fallback":"A02.Turn.Fallback","completions":[
   {"id":"answered","next":"A02.Close","writes":{"set":{"A02.Answer":"answered"}}},
   {"id":"waited","next":"A02.Close","writes":{"set":{"A02.Answer":"waited"}}}]},
 {"id":"A02.Close","objective":"A02.Close.Obj","verbs":["leave"],"saveAnchor":"A02.End","fallback":"A02.Close.Fallback","fixedFacts":[],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
F = ('paraphrase', 'Bhishma Parva, frame')
add('A02.Open',[
 ('A02.Open.King.01','dhritarashtra',"You are walking slowly, Sanjaya. For eighteen days you ran the length of this hall."),
 ('A02.Open.Sanjaya.01','sanjaya',"For eighteen days there was something to bring you."),
 ('A02.Open.King.02','dhritarashtra',"There were a hundred seats along that wall. I had them made to one measure so that I could know my sons by where their voices came from. Tell me what is on them."),
 ('A02.Open.Sanjaya.02','sanjaya',"Dust on most. A folded cloth on one. Somebody has put a lamp on Duryodhana's, and it is lit."),
 ('A02.Open.King.03','dhritarashtra',"On the first morning I asked you what they did, my sons and Pandu's, when they met on that field. You have told me. Every arrow. I asked for it and you gave it.", *F),
 ('A02.Open.Sanjaya.03','sanjaya',"I was given eyes for it. They were taken back when the last of them fell. I see this hall now, and you, and nothing further off.", *F),
 ('A02.Open.King.04','dhritarashtra',"Then you are as I am, and I can ask you a thing I could not ask a man who saw everything."),
])
add('A02.Turn',[
 ('A02.Turn.King.01','dhritarashtra',"In this hall they dragged a woman in by her hair and I heard it, and I said nothing until the jackals howled. Krishna stood where you are standing and asked for five villages, and I said: speak to my son."),
 ('A02.Turn.King.02','dhritarashtra',"Was there a day, Sanjaya? One day when a word from this seat would have stopped it?"),
 ('A02.Turn.King.Wait.01','dhritarashtra',"You are not answering."),
 ('A02.Turn.King.Wait.02','dhritarashtra',"I can hear the lamp. I could never hear it when the hall was full."),
 ('A02.Turn.King.Wait.03','dhritarashtra',"That is an answer. A man does not take this long to say no."),
 ('A02.Turn.Sanjaya.Answer.01','sanjaya',"There were many days. You knew each one while it was happening. You asked me this after every one of them, and I told you, and you said it was fate."),
 ('A02.Turn.Sanjaya.Answer.02','sanjaya',"I am not saying it to wound you. I am the one who is left to say it, and you asked."),
 ('A02.Turn.King.Answer.01','dhritarashtra',"Yes. I asked so that somebody would say it in this room, aloud, where they sat."),
])
add('A02.Close',[
 ('A02.Close.King.Answered','dhritarashtra',"I was blind in the eyes from birth. The other blindness I chose, each morning, because I loved him. Write that I said it."),
 ('A02.Close.King.Waited','dhritarashtra',"You were always kinder than the truth you carried. Do not be. There is a girl by the Pandava rope who writes names down. Somebody should write mine, and what I did not do."),
 ('A02.Close.Sanjaya.01','sanjaya',"The carts are ready. Gandhari is waiting with the women. They are going to the field."),
 ('A02.Close.King.01','dhritarashtra',"Lead me past the seats. Slowly. I want to put my hand on each one."),
 ('A02.Close.Sanjaya.02','sanjaya',"A hundred, on the left. I will count them for you."),
 ('A02.Close.King.02','dhritarashtra',"No. Do not count. Say their names."),
])

STRINGS = {
 'A02.Title': 'The Question', 'A02.Rule': CHAPTER["uniqueRule"],
 'A02.Open.Obj':'Walk the hall to the king','A02.Open.Fallback':'He is at the far end, under the one lamp',
 'A02.Turn.Obj':'He has asked','A02.Turn.Fallback':'You may answer, or you may let the silence stand',
 'A02.Turn.Answer':'Answer him','A02.Turn.Silence':'The silence stands',
 'A02.Close.Obj':'Lead him out','A02.Close.Fallback':'Walk him back down the hall, past the seats',
 'A02.Close.Lead':'Take his arm',
 'Speaker.dhritarashtra':'Dhritarashtra','Speaker.sanjaya':'Sanjaya',
}

LEDGER = [
    ("INV.A02.Hall", "invention", "The scene in the emptied hall after the war: the hundred seats made to one measure, the lamp on Duryodhana's seat, Sanjaya's sight having been withdrawn, Dhritarashtra's last question, the real-time choice of whether Sanjaya answers or lets the silence stand, the king's words in either case, and the walk out past the seats. The events the king refers to (the dice hall, Krishna's embassy, his question to Sanjaya on the first morning) are the epic's.", "Original to this game", True),
]
PEOPLE = []
