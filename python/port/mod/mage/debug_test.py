import mage
from kandinsky import fill_rect


class MainScene(mage.Scene):
    def update(self, app):
        pass

    def render(self):
        fill_rect(100, 100, 50, 50, (255, 0, 0))


app = mage.App(True)
app.scenes.push(MainScene())
app.run()
