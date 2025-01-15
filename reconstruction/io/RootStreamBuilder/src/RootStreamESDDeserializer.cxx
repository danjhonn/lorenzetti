#include "CaloCell/CaloCellContainer.h"
#include "EventInfo/EventInfoContainer.h"
#include "TruthParticle/TruthParticleContainer.h"
#include "CaloCell/CaloCellConverter.h"
#include "CaloCell/CaloDetDescriptorConverter.h"
#include "EventInfo/EventInfoConverter.h"
#include "TruthParticle/TruthParticleConverter.h"
#include "EventInfo/EventSeedConverter.h"
#include "RootStreamESDDeserializer.h"
#include "GaugiKernel/EDM.h"


using namespace SG;
using namespace Gaugi;



RootStreamESDDeserializer::RootStreamESDDeserializer( std::string name ) : 
  IMsgService(name),
  Algorithm()
{
  declareProperty( "InputFile"              , m_inputFile=""                         );
  declareProperty( "InputEventKey"          , m_eventKey="Events"                    );
  declareProperty( "InputTruthKey"          , m_truthKey="Particles"                 );
  declareProperty( "InputCellsKey"          , m_cellsKey="Cells"                     );
  declareProperty( "InputSeedsKey"          , m_seedsKey="Seeds"                     );
     
  declareProperty( "OutputLevel"            , m_outputLevel=1                        );
  declareProperty( "NtupleName"             , m_ntupleName="CollectionTree"          );
  declareProperty( "OutputCellsNtupleName"  , m_outputCellsNtupleName="cells"        );
  declareProperty( "OutputBCNtupleName"     , m_outputBCNtupleName="bunch_crossings" );
}

//!=====================================================================

RootStreamESDDeserializer::~RootStreamESDDeserializer()
{}

//!=====================================================================

StatusCode RootStreamESDDeserializer::initialize()
{
  MSG_INFO("Initializing...");

  CHECK_INIT();
  setMsgLevel(m_outputLevel);
  return StatusCode::SUCCESS;
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::finalize()
{
  return StatusCode::SUCCESS;
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::bookHistograms( EventContext &ctx ) const
{
  MSG_INFO("Booking Histograms...");

  auto store = ctx.getStoreGateSvc();
  TFile *file = new TFile(m_inputFile.c_str(), "read");
  store->decorate( "events", file );

  store->cd();
  int sampling                = -1;
  int detector                = -1;
  int bcid                    = 0;
  int hash                    = 0;
  int eventNumber             = 0;
  float eta                   = 0;
  float phi                   = 0;
  float deta                  = 0;
  float dphi                  = 0;
  float e                     = 0;
  float tau                   = 0;
  float edep                  = 0;
  float tof                   = 0;
  float bc_edep               = 0;
  float bc_tof                = 0;
  float pedestal              = 0;
  std::vector<float> *pulse   = nullptr;
  std::vector<float> *time    = nullptr;


  TTree *cellsTree = new TTree(m_outputCellsNtupleName.c_str(), "");
  cellsTree->Branch("event_number"    , &eventNumber);
  cellsTree->Branch("cell_hash"       , &hash);
  cellsTree->Branch("cell_sampling"   , &sampling);
  cellsTree->Branch("cell_detector"   , &detector);
  cellsTree->Branch("cell_eta"        , &eta);
  cellsTree->Branch("cell_phi"        , &phi);
  cellsTree->Branch("cell_deta"       , &deta);
  cellsTree->Branch("cell_dphi"       , &dphi);
  cellsTree->Branch("cell_e"          , &e);
  cellsTree->Branch("cell_tau"        , &tau);
  cellsTree->Branch("cell_edep"       , &edep);
  cellsTree->Branch("cell_tof"        , &tof);
  cellsTree->Branch("cell_pedestal"   , &pedestal);
  cellsTree->Branch("cell_pulse"      , &pulse);
  cellsTree->Branch("cell_bc_timing"  , &time);

  TTree *BCTree = new TTree(m_outputBCNtupleName.c_str(), "");
  BCTree->Branch("event_number" , &eventNumber);
  BCTree->Branch("cell_hash"    , &hash);
  BCTree->Branch("bc_id"        , &bcid);
  BCTree->Branch("bc_edep"      , &bc_edep);
  BCTree->Branch("bc_tof"       , &bc_tof);


  store->add(cellsTree);
  store->add(BCTree);
  
  return StatusCode::SUCCESS; 
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::pre_execute( EventContext &/*ctx*/ ) const
{
  return StatusCode::SUCCESS;
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::execute( EventContext &/*ctx*/, const G4Step * /*step*/ ) const
{
  return StatusCode::SUCCESS;
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::execute( EventContext &ctx, int evt ) const
{
  MSG_INFO("Deserializing...");
  return deserialize( evt, ctx );
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::post_execute( EventContext &/*ctx*/ ) const
{
  return StatusCode::SUCCESS;
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::fillHistograms( EventContext &/*ctx*/ ) const
{
  return StatusCode::SUCCESS;
}

//!=====================================================================

StatusCode RootStreamESDDeserializer::deserialize( int evt, EventContext &ctx ) const
{
  std::vector<xAOD::CaloDetDescriptor_t > *collection_descriptor = nullptr;
  std::vector<xAOD::CaloCell_t          > *collection_cells      = nullptr;
  std::vector<xAOD::EventInfo_t         > *collection_event      = nullptr;
  std::vector<xAOD::EventSeed_t         > *collection_seeds      = nullptr;
  std::vector<xAOD::TruthParticle_t     > *collection_truth      = nullptr;

  MSG_DEBUG( "Link all branches..." );

  auto store = ctx.getStoreGateSvc();
  TFile *file = (TFile*)store->decorator("events");
  TTree *tree = (TTree*)file->Get(m_ntupleName.c_str());

  InitBranch( tree, ("EventInfoContainer_"         + m_eventKey).c_str() , &collection_event     );
  InitBranch( tree, ("EventSeedContainer_"         + m_seedsKey).c_str() , &collection_seeds     );
  InitBranch( tree, ("TruthParticleContainer_"     + m_truthKey).c_str() , &collection_truth     );
  InitBranch( tree, ("CaloCellContainer_"          + m_cellsKey).c_str() , &collection_cells     );
  InitBranch( tree, ("CaloDetDescriptorContainer_" + m_cellsKey).c_str() , &collection_descriptor);

  tree->GetEntry( evt );

  store->cd();
  TTree *cellsTree = store->tree(m_outputCellsNtupleName.c_str());
  TTree *BCTree    = store->tree(m_outputBCNtupleName.c_str());

  int sampling                = -1;
  int detector                = -1;
  int bcid                    = 0;
  int hash                    = 0;
  float eta                   = 0;
  float phi                   = 0;
  float deta                  = 0;
  float dphi                  = 0;
  float e                     = 0;
  float tau                   = 0;
  float edep                  = 0;
  float tof                   = 0;
  float bc_edep               = 0;
  float bc_tof                = 0;
  float pedestal              = 0;
  std::vector<float> *pulse   = nullptr;
  std::vector<float> *time    = nullptr;

  InitBranch( cellsTree,  "event_number"    , &evt);
  InitBranch( cellsTree,  "cell_hash"       , &hash);
  InitBranch( cellsTree,  "cell_sampling"   , &sampling);
  InitBranch( cellsTree,  "cell_detector"   , &detector);
  InitBranch( cellsTree,  "cell_eta"        , &eta);
  InitBranch( cellsTree,  "cell_phi"        , &phi);
  InitBranch( cellsTree,  "cell_deta"       , &deta);
  InitBranch( cellsTree,  "cell_dphi"       , &dphi);
  InitBranch( cellsTree,  "cell_e"          , &e);
  InitBranch( cellsTree,  "cell_tau"        , &tau);
  InitBranch( cellsTree,  "cell_edep"       , &edep);
  InitBranch( cellsTree,  "cell_tof"        , &tof);
  InitBranch( cellsTree,  "cell_pedestal"   , &pedestal);
  InitBranch( cellsTree,  "cell_pulse"      , &pulse);
  InitBranch( cellsTree,  "cell_bc_timing"  , &time);

  InitBranch( BCTree,     "event_number"    , &evt);
  InitBranch( BCTree,     "cell_hash"       , &hash);
  InitBranch( BCTree,     "bc_id"           , &bcid);
  InitBranch( BCTree,     "bc_edep"         , &bc_edep);
  InitBranch( BCTree,     "bc_tof"          , &bc_tof);

  MSG_DEBUG("Deserialize CaloDetDescriptor... ");
  {
    std::map<int, xAOD::CaloDetDescriptor*> descriptor_links;
    int link=0;
    MSG_DEBUG(collection_descriptor->size());
    for (auto &descriptor_t : *collection_descriptor )
    {
      //MSG_DEBUG(descriptor_t.hash);
      xAOD::CaloDetDescriptor *descriptor = nullptr;
      xAOD::CaloDetDescriptorConverter cnv;
      cnv.convert(descriptor_t, descriptor); // alloc memory
      descriptor_links[link] = descriptor;
      link++;
    }

    SG::WriteHandle<xAOD::CaloCellContainer> container(m_cellsKey, ctx);
    container.record( std::unique_ptr<xAOD::CaloCellContainer>(new xAOD::CaloCellContainer()));

    for ( auto &cell_t : *collection_cells )
    {
      xAOD::CaloCell *cell = nullptr;
      xAOD::CaloCellConverter cnv;
      cnv.convert(cell_t, cell); // alloc memory
      cell->setDescriptor( descriptor_links[cell_t.descriptor_link] );
      container->push_back(cell);
    }

    for ( auto &cell : **container )
    {
      const xAOD::CaloDetDescriptor *descriptor = cell->descriptor();

      eta       = cell->eta();
      phi       = cell->phi();
      deta      = cell->deltaEta();
      dphi      = cell->deltaPhi();
      e         = cell->e();
      tau       = cell->tau();
      edep      = descriptor->edep();
      tof       = descriptor->tof();
      hash      = descriptor->hash();
      sampling  = descriptor->sampling();
      detector  = descriptor->detector();
      pedestal  = descriptor->pedestal();

      auto pulse_aux = descriptor->pulse();
      pulse = &pulse_aux;

      auto time_aux = descriptor->time();
      time = &time_aux;

      for ( int id = descriptor->bcid_start(); id <= descriptor->bcid_end(); ++id )
      {
        bcid    = id;
        bc_edep = descriptor->edep(id);
        bc_tof  = descriptor->tof(id);

        BCTree->Fill();
      }

      cellsTree->Fill();
    }
  }

  sampling = -1;
  detector = -1;
  bcid     = 0;
  hash     = 0;
  eta      = 0;
  phi      = 0;
  deta     = 0;
  dphi     = 0;
  e        = 0;
  tau      = 0;
  edep     = 0;
  tof      = 0;
  bc_edep  = 0;
  bc_tof   = 0;
  pedestal = 0;

  delete collection_descriptor;
  delete collection_seeds     ;
  delete collection_cells     ;
  delete collection_event     ;
  delete collection_truth     ;

  return StatusCode::SUCCESS;
}

//!=====================================================================

template <class T>
void RootStreamESDDeserializer::InitBranch(TTree* fChain, std::string branch_name, T* param) const
{
  std::string bname = branch_name;
  if (fChain->GetAlias(bname.c_str()))
     bname = std::string(fChain->GetAlias(bname.c_str()));

  if (!fChain->FindBranch(bname.c_str()) ) {
    MSG_WARNING( "unknown branch " << bname );
    return;
  }
  fChain->SetBranchStatus(bname.c_str(), 1.);
  fChain->SetBranchAddress(bname.c_str(), param);
}

