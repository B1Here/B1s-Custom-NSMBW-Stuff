class SpriteImage_Crab(SLib.SpriteImage):
    def __init__(self, parent):
        super().__init__(parent, 1.5)
        self.spritebox.shown = False
        self.dimensions = (1 / self.scale, 11 / self.scale, 22 / self.scale, 13 / self.scale)
        self.track_object = SLib.AuxiliaryTrackObject(parent, 16, 16, SLib.AuxiliaryTrackObject.Horizontal)
        self.aux_image = SLib.AuxiliaryImage(parent, 22, 13)
        self.aux_image.image = ImageCache['Crab']
        self.aux.append(self.track_object)
        self.aux.append(self.aux_image)

    @staticmethod
    def loadImages() -> None:
        SLib.loadIfNotInImageCache("Crab", "crab.png")

    def dataChanged(self):
        track_width = (self.parent.spritedata[5] >> 4 & 7) + 1
        self.track_object.setSize((track_width * 16) + self.width + (2 / 1.5), 16)
        self.track_object.setPos(((-track_width / 2) * 24) - 1, -self.height / 2)
