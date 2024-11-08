__all__ = ["RootStreamESDDeserializer"]

from GaugiKernel import Cpp
from GaugiKernel.macros import *
import ROOT

class RootStreamESDDeserializer( Cpp ):

  def __init__( self, name,
                InputEventKey         : str,
                InputTruthKey         : str,
                InputCellsKey         : str,
                InputSeedsKey         : str,
                InputFile             : str,
                OutputLevel           : int=0,
                NtupleName            : str="CollectionTree",
                OutputCellsNtupleName : str="cells",
                OutputBCNtupleName    : str="bunch_crossings",
                ):

    Cpp.__init__(self, ROOT.RootStreamESDDeserializer(name))
    self.setProperty( "InputEventKey"         , InputEventKey         )
    self.setProperty( "InputTruthKey"         , InputTruthKey         )
    self.setProperty( "InputCellsKey"         , InputCellsKey         )
    self.setProperty( "InputSeedsKey"         , InputSeedsKey         )
    self.setProperty( "InputFile"             , InputFile             )
    self.setProperty( "OutputLevel"           , OutputLevel           )
    self.setProperty( "NtupleName"            , NtupleName            )
    self.setProperty( "OutputCellsNtupleName" , OutputCellsNtupleName )
    self.setProperty( "OutputBCNtupleName"    , OutputBCNtupleName    )

    f = ROOT.TFile( self.InputFile, "read" )
    t = f.Get( self.NtupleName )
    self.__entries = t.GetEntries()


  def GetEntries(self):
    return self.__entries


  def merge(self, acc):
    acc.SetReader(self)